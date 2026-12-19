// audio_sdl.cpp - SDL3 audio backend for NOAH.
//
// Implements:
//   - InitDirectSound / ReleaseDirectSound (SDL3 default playback device)
//   - CVoiceSet (5-voice polyphonic WAV sound effect playback)
//   - CMixer (master/wave/music volume gain control)
//   - CAdpcm + FindMusicFile + PlayMusic + StopMusic + MusicWatchdog
//     (streaming IMA ADPCM music from music.pak / data/music/NNN.adp)

#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "Mixer.h"
#include "Music.h"
#include "Wave.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

// --- Globals expected by core game modules ---
LPDIRECTSOUND g_directSound  = nullptr;
int           g_useSound     = 1;
CAdpcm        g_adpcm;
int           g_musicTrack   = -1;
int           g_musicGroup   = -1;
bool          g_stopMusic    = false;
char          g_discDrive    = 0;
bool          g_discFound    = false;
int           g_musicPlaying = 0;

namespace noah::audio {

static SDL_AudioDeviceID s_device = 0;
static std::atomic<float> s_sfxGain{1.0f};
static std::atomic<float> s_musicGain{1.0f};
static std::atomic<bool> s_musicEnabled{true};
static std::mutex s_audioMutex;

SDL_AudioDeviceID getDevice() {
    if (!s_device) {
        if (!SDL_WasInit(SDL_INIT_AUDIO)) {
            if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
                std::fprintf(stderr, "[NOAH audio] SDL_InitSubSystem(AUDIO) failed: %s\n", SDL_GetError());
                return 0;
            }
        }
        s_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (!s_device) {
            std::fprintf(stderr, "[NOAH audio] SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
        }
    }
    return s_device;
}

float getMusicGain() { return s_musicEnabled.load(std::memory_order_relaxed) ? s_musicGain.load(std::memory_order_relaxed) : 0.0f; }
float getSfxGain()   { return s_sfxGain.load(std::memory_order_relaxed); }
void setMusicEnabled(bool en) { s_musicEnabled.store(en, std::memory_order_relaxed); }
void setSfxVolume(float v)    { s_sfxGain.store(std::clamp(v, 0.0f, 1.0f), std::memory_order_relaxed); }
void setMusicVolume(float v)  { s_musicGain.store(std::clamp(v, 0.0f, 1.0f), std::memory_order_relaxed); }

} // namespace noah::audio

int InitDirectSound() {
    SDL_AudioDeviceID dev = noah::audio::getDevice();
    if (!dev) return 0;
    g_directSound = reinterpret_cast<LPDIRECTSOUND>(static_cast<uintptr_t>(dev));
    return 1;
}

void ReleaseDirectSound() {
    g_adpcm.Close();
    if (noah::audio::s_device) {
        SDL_CloseAudioDevice(noah::audio::s_device);
        noah::audio::s_device = 0;
    }
    g_directSound = nullptr;
}

#ifndef MIXERLINE_COMPONENTTYPE_DST_SPEAKERS
#define MIXERLINE_COMPONENTTYPE_DST_SPEAKERS    0x00000004
#endif
#ifndef MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER
#define MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER 0x00001004
#endif
#ifndef MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC
#define MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC 0x00001005
#endif

// --- CMixer ---

CMixer::CMixer(DWORD componentType)
    : m_max(65535), m_min(0), m_type(componentType), m_hMixer(nullptr) {
    std::memset(&m_control, 0, sizeof(m_control));
}

CMixer::~CMixer() = default;

DWORD CMixer::GetValue(int) {
    float g = (m_type == MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC ||
               m_type == MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER)
                  ? noah::audio::s_musicGain.load(std::memory_order_relaxed)
                  : noah::audio::s_sfxGain.load(std::memory_order_relaxed);
    return static_cast<DWORD>(std::clamp(g, 0.0f, 1.0f) * 65535.0f);
}

void CMixer::SetValue(DWORD value, DWORD scale) {
    if (scale == 0) return;
    float g = std::clamp(static_cast<float>(value) / static_cast<float>(scale), 0.0f, 1.0f);
    if (m_type == MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC ||
        m_type == MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER) {
        noah::audio::s_musicGain.store(g, std::memory_order_relaxed);
    } else if (m_type == MIXERLINE_COMPONENTTYPE_DST_SPEAKERS) {
        noah::audio::s_sfxGain.store(g, std::memory_order_relaxed);
        noah::audio::s_musicGain.store(g, std::memory_order_relaxed);
    } else {
        noah::audio::s_sfxGain.store(g, std::memory_order_relaxed);
    }
}

// --- CVoiceSet (5-voice polyphonic SFX) ---

namespace {

struct VoiceSetState {
    static constexpr int kVoices = 5;
    std::vector<uint8_t> pcm;
    SDL_AudioSpec spec{};
    SDL_AudioStream* streams[kVoices] = {};
    int nextVoice = 0;
    bool looping = false;

    ~VoiceSetState() { destroyStreams(); }

    void destroyStreams() {
        for (auto& s : streams) {
            if (s) {
                SDL_SetAudioStreamGetCallback(s, nullptr, nullptr);
                SDL_DestroyAudioStream(s);
                s = nullptr;
            }
        }
    }

    static void SDLCALL loopCallback(void* userdata, SDL_AudioStream* stream, int additional, int /*total*/) {
        auto* st = static_cast<VoiceSetState*>(userdata);
        if (!st || !st->looping || st->pcm.empty()) return;
        int fed = 0;
        while (fed < additional) {
            SDL_PutAudioStreamData(stream, st->pcm.data(), static_cast<int>(st->pcm.size()));
            fed += static_cast<int>(st->pcm.size());
        }
    }
};

std::unordered_map<CVoiceSet*, std::unique_ptr<VoiceSetState>> s_voiceSets;

} // namespace

CVoiceSet::CVoiceSet() {
    for (int i = 0; i < 5; ++i) m_buffers[i] = nullptr;
}

CVoiceSet::CVoiceSet(IDirectSoundBuffer*) : CVoiceSet() {}

CVoiceSet::~CVoiceSet() { Release(); }

int CVoiceSet::Create(int dataSize, void* data, void* format) {
    Release();
    if (!data || !format || dataSize <= 0) return 0;

    const auto* wfx = static_cast<const WAVEFORMATEX*>(format);
    if (wfx->wFormatTag != WAVE_FORMAT_PCM) return 0;
    if (wfx->nChannels == 0 || wfx->nSamplesPerSec == 0) return 0;

    SDL_AudioFormat fmt = SDL_AUDIO_UNKNOWN;
    if (wfx->wBitsPerSample == 8) {
        fmt = SDL_AUDIO_U8;
    } else if (wfx->wBitsPerSample == 16) {
        fmt = SDL_AUDIO_S16LE;
    } else {
        return 0;
    }

    auto st = std::make_unique<VoiceSetState>();
    st->spec.format = fmt;
    st->spec.channels = static_cast<int>(wfx->nChannels);
    st->spec.freq = static_cast<int>(wfx->nSamplesPerSec);
    st->pcm.assign(static_cast<const uint8_t*>(data),
                   static_cast<const uint8_t*>(data) + dataSize);

    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    s_voiceSets[this] = std::move(st);
    return 1;
}

void CVoiceSet::Release() {
    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    s_voiceSets.erase(this);
    for (int i = 0; i < 5; ++i) m_buffers[i] = nullptr;
}

void CVoiceSet::Play(int) {
    if (!g_useSound) return;
    SDL_AudioDeviceID dev = noah::audio::getDevice();
    if (!dev) return;

    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    auto it = s_voiceSets.find(this);
    if (it == s_voiceSets.end() || !it->second || it->second->pcm.empty()) return;
    VoiceSetState* st = it->second.get();
    st->looping = false;

    int slot = -1;
    for (int i = 0; i < VoiceSetState::kVoices; ++i) {
        if (!st->streams[i] || SDL_GetAudioStreamQueued(st->streams[i]) == 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = st->nextVoice;
        st->nextVoice = (st->nextVoice + 1) % VoiceSetState::kVoices;
    }

    if (!st->streams[slot]) {
        st->streams[slot] = SDL_CreateAudioStream(&st->spec, nullptr);
        if (!st->streams[slot]) return;
        SDL_BindAudioStream(dev, st->streams[slot]);
    } else {
        SDL_SetAudioStreamGetCallback(st->streams[slot], nullptr, nullptr);
        SDL_ClearAudioStream(st->streams[slot]);
    }

    SDL_SetAudioStreamGain(st->streams[slot], noah::audio::getSfxGain());
    SDL_PutAudioStreamData(st->streams[slot], st->pcm.data(), static_cast<int>(st->pcm.size()));
}

void CVoiceSet::PlayLooped() {
    if (!g_useSound) return;
    SDL_AudioDeviceID dev = noah::audio::getDevice();
    if (!dev) return;

    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    auto it = s_voiceSets.find(this);
    if (it == s_voiceSets.end() || !it->second || it->second->pcm.empty()) return;
    VoiceSetState* st = it->second.get();
    st->looping = true;

    if (!st->streams[0]) {
        st->streams[0] = SDL_CreateAudioStream(&st->spec, nullptr);
        if (!st->streams[0]) return;
        SDL_BindAudioStream(dev, st->streams[0]);
    } else {
        SDL_ClearAudioStream(st->streams[0]);
    }
    SDL_SetAudioStreamGain(st->streams[0], noah::audio::getSfxGain());
    SDL_SetAudioStreamGetCallback(st->streams[0], VoiceSetState::loopCallback, st);
    SDL_PutAudioStreamData(st->streams[0], st->pcm.data(), static_cast<int>(st->pcm.size()));
}

void CVoiceSet::StopAll() {
    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    auto it = s_voiceSets.find(this);
    if (it == s_voiceSets.end() || !it->second) return;
    VoiceSetState* st = it->second.get();
    st->looping = false;
    for (auto* s : st->streams) {
        if (s) {
            SDL_SetAudioStreamGetCallback(s, nullptr, nullptr);
            SDL_ClearAudioStream(s);
        }
    }
}

// --- CAdpcm (streaming IMA ADPCM background music from music.pak) ---

namespace {

static const int s_indexTable[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8,
};

static const int s_stepTable[89] = {
        7,     8,     9,    10,    11,    12,    13,    14,    16,    17,
       19,    21,    23,    25,    28,    31,    34,    37,    41,    45,
       50,    55,    60,    66,    73,    80,    88,    97,   107,   118,
      130,   143,   157,   173,   190,   209,   230,   253,   279,   307,
      337,   371,   408,   449,   494,   544,   598,   658,   724,   796,
      876,   963,  1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
     2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,
     5894,  6484,  7132,  7845,  8630,  9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

struct AdpHeader {
    int32_t bits;
    int32_t rate;
    int32_t channels;
    int32_t samples;
};

struct AdpcmStreamState {
    std::vector<uint8_t> adpData;
    int rate = 22050;
    int channels = 2;
    int totalSamples = 0;
    int samplePos = 0;
    size_t bytePos = 0;
    bool hiNibble = false;
    uint8_t curByte = 0;
    bool loop = true;
    bool playing = false;
    AdpcmChannel ch[2] = {};
    SDL_AudioStream* stream = nullptr;

    void resetDecoder() {
        samplePos = 0;
        bytePos = 0;
        hiNibble = false;
        curByte = 0;
        ch[0] = {0, 0};
        ch[1] = {0, 0};
    }

    static void SDLCALL getCallback(void* userdata, SDL_AudioStream* stream, int additional, int /*total*/) {
        auto* st = static_cast<AdpcmStreamState*>(userdata);
        if (!st || !st->playing || st->adpData.empty() || st->totalSamples <= 0) return;

        SDL_SetAudioStreamGain(stream, noah::audio::getMusicGain());

        int wantSamples = std::max(additional / 2, 2048);
        if (st->channels == 2 && (wantSamples & 1)) ++wantSamples;

        std::vector<int16_t> pcm;
        pcm.reserve(static_cast<size_t>(wantSamples));

        while (static_cast<int>(pcm.size()) < wantSamples && st->playing) {
            if (st->samplePos >= st->totalSamples || (!st->hiNibble && st->bytePos >= st->adpData.size())) {
                if (st->loop) {
                    st->resetDecoder();
                } else {
                    st->playing = false;
                    break;
                }
            }

            int nibble = 0;
            if (!st->hiNibble) {
                st->curByte = st->adpData[st->bytePos++];
                nibble = st->curByte & 0x0F;
                st->hiNibble = true;
            } else {
                nibble = (st->curByte >> 4) & 0x0F;
                st->hiNibble = false;
            }

            AdpcmChannel& c = st->ch[(st->channels == 2) ? (st->samplePos & 1) : 0];
            int diff = (s_stepTable[c.index] * ((nibble & 7) * 2 + 1)) >> 3;
            if (nibble & 8) {
                c.pred -= diff;
                if (c.pred < -32768) c.pred = -32768;
            } else {
                c.pred += diff;
                if (c.pred > 32767) c.pred = 32767;
            }
            c.index = std::clamp(c.index + s_indexTable[nibble], 0, 88);
            pcm.push_back(static_cast<int16_t>(c.pred));
            ++st->samplePos;
        }

        if (!pcm.empty()) {
            SDL_PutAudioStreamData(stream, pcm.data(), static_cast<int>(pcm.size() * sizeof(int16_t)));
        }
    }
};

std::unique_ptr<AdpcmStreamState> s_musicState;

static const short s_musicFiles[143 * 2] = {
      2, 102,   3, 103,   4, 104,   5, 105,   6, 106,   7, 107,
      8, 108,   9, 109,  10, 110,  11, 111,  12, 112,  13, 113,
     14, 114,  15, 115,  16, 116,  17, 117,  18, 118,  19, 119,
     20, 120,  21, 121,  22, 122,  83, 199,

      2, 202,   3, 203,   4, 204,   5, 205,   6, 206,   7, 207,
      8, 208,   9, 209,  10, 210,  11, 211,  23, 212,  24, 213,
     25, 214,  26, 215,  17, 216,  18, 217,  27, 218,  28, 219,
     29, 220,  22, 221,  30, 222,  31, 223,  50, 224,  32, 225,
     33, 226,  34, 227,  19, 228,  35, 229,  36, 230,  37, 231,
     83, 299,

      2, 302,   3, 303,   4, 304,   5, 305,   6, 306,   7, 307,
      8, 308,  38, 309,  10, 310,  39, 311,  40, 312,  41, 313,
     42, 314,  43, 315,  25, 316,  14, 317,  44, 318,  45, 319,
     46, 320,  47, 321,  48, 322,  49, 323,  50, 324,  51, 325,
     52, 326,  53, 327,  54, 328,  55, 329,  56, 330,  57, 331,
     83, 399,

      2, 402,   3, 403,   4, 404,   5, 405,   6, 406,   7, 407,
      8, 408,  58, 409,  10, 410,  59, 411,  25, 412,  43, 413,
     24, 414,  60, 415,  33, 416,  84, 417,  44, 418,  45, 419,
     61, 420,  62, 421,  63, 422,  64, 423,  50, 424,  51, 425,
     52, 426,  53, 427,  57, 428,  34, 429,  65, 430,  83, 499,

      2, 502,   3, 503,   4, 504,   5, 505,   6, 506,   7, 507,
     66, 508,  67, 509,  21, 510,  68, 511,  69, 512,  70, 513,
     35, 514,  71, 515,  72, 516,  73, 517,  64, 518,  57, 519,
     74, 520,  75, 521,  76, 522,  77, 523,  78, 524,  79, 525,
     80, 526,  81, 527,  82, 528,   9, 529,  83, 599,
};

} // namespace

CAdpcm::CAdpcm()
    : m_buffer(nullptr), m_created(0), m_loopStart(0), m_end(0), m_lastPlay(0),
      m_wrapBase(0), m_write(0), m_loop(0), m_length(0), m_channels(0),
      m_bytesPerSec(0), m_bufferSize(0) {
    m_state[0] = {0, 0};
    m_state[1] = {0, 0};
}

CAdpcm::~CAdpcm() { Close(); }

void CAdpcm::Close() { Stop(); }

int CAdpcm::IsPlaying() {
    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    return (s_musicState && s_musicState->playing) ? 1 : 0;
}

int CAdpcm::Load(const char* name, int) {
    Stop();
    if (!name || !*name) return 1;

    SetCurrentDir("data\\music\\");
    CDataFile file;
    if (!file.Open(name, 0)) {
        return 1;
    }

    int totalSize = file.Size();
    if (totalSize <= static_cast<int>(sizeof(AdpHeader))) {
        file.Close();
        return 1;
    }

    AdpHeader hdr{};
    file.Read(&hdr, sizeof(hdr));
    if (hdr.rate <= 0 || (hdr.channels != 1 && hdr.channels != 2) || hdr.samples <= 0) {
        file.Close();
        return 1;
    }

    int dataBytes = totalSize - static_cast<int>(sizeof(AdpHeader));
    auto st = std::make_unique<AdpcmStreamState>();
    st->adpData.resize(static_cast<size_t>(dataBytes));
    file.Read(st->adpData.data(), dataBytes);
    file.Close();

    st->rate = hdr.rate;
    st->channels = hdr.channels;
    st->totalSamples = hdr.samples;
    st->resetDecoder();

    m_channels = hdr.channels;
    m_bytesPerSec = hdr.rate * (hdr.bits / 8) * hdr.channels;
    m_bufferSize = m_bytesPerSec * 5;
    m_length = hdr.samples * 2;

    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    s_musicState = std::move(st);
    return 0;
}

void CAdpcm::Play(int loop) {
    SDL_AudioDeviceID dev = noah::audio::getDevice();
    if (!dev) return;

    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    if (!s_musicState || s_musicState->adpData.empty()) return;

    s_musicState->loop = (loop != 0);
    s_musicState->playing = true;
    s_musicState->resetDecoder();

    if (s_musicState->stream) {
        SDL_SetAudioStreamGetCallback(s_musicState->stream, nullptr, nullptr);
        SDL_DestroyAudioStream(s_musicState->stream);
        s_musicState->stream = nullptr;
    }

    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16LE;
    spec.channels = s_musicState->channels;
    spec.freq = s_musicState->rate;

    s_musicState->stream = SDL_CreateAudioStream(&spec, nullptr);
    if (!s_musicState->stream) return;

    SDL_SetAudioStreamGain(s_musicState->stream, noah::audio::getMusicGain());
    SDL_SetAudioStreamGetCallback(s_musicState->stream, AdpcmStreamState::getCallback, s_musicState.get());
    SDL_BindAudioStream(dev, s_musicState->stream);
}

void CAdpcm::Stop() {
    std::lock_guard<std::mutex> lock(noah::audio::s_audioMutex);
    if (s_musicState) {
        s_musicState->playing = false;
        if (s_musicState->stream) {
            SDL_SetAudioStreamGetCallback(s_musicState->stream, nullptr, nullptr);
            SDL_DestroyAudioStream(s_musicState->stream);
            s_musicState->stream = nullptr;
        }
        s_musicState.reset();
    }
    m_buffer = nullptr;
}

void CAdpcm::Refill() {}
void CAdpcm::SetVolume(int) {}

int __fastcall FindMusicFile(int group, int track) {
    int key = group * 100 + track;
    for (int idx = 0; idx < 143; ++idx) {
        if ((group <= 0 && s_musicFiles[idx * 2 + 1] % 100 == track) ||
            s_musicFiles[idx * 2 + 1] == key) {
            return s_musicFiles[idx * 2];
        }
    }
    return -1;
}

void __fastcall PlayMusic(int group, int track) {
    if (!noah::audio::s_musicEnabled.load(std::memory_order_relaxed)) return;
    if (g_musicTrack == track && g_musicGroup == group) return;
    int fileNo = FindMusicFile(group, track);
    g_adpcm.Close();
    if (fileNo == -1) return;

    char name[64];
    std::snprintf(name, sizeof(name), "%03d.adp", fileNo);
    if (g_adpcm.Load(name, 0) == 0) {
        g_adpcm.Play(1);
        g_musicGroup = group;
        g_musicTrack = track;
        g_musicPlaying = 1;
        g_stopMusic = false;
    }
}

bool MusicWatchdog() {
    return true;
}

void StopMusic() {
    g_musicTrack = -1;
    if (g_musicPlaying == 0) return;
    g_musicPlaying = 0;
    g_adpcm.Close();
}

bool __fastcall CheckMusicDisc(int) { return true; }
bool __fastcall CheckDvd(int) { return true; }
