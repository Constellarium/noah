#include "Common.h"
#include "App.h"
#include "Device.h"
#include "Music.h"
#include "Wave.h"
#include "Mixer.h"
#include "AviPlayer.h"
#include "MovieFrame.h"
#include "TextRes.h"
#include "SceneManager.h"
#include "Setup.h"
#include "platform/platform.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>

namespace noah::input {
void onMouseWheel(float y);
}

// App & window globals
LPDIRECTSOUND g_directSound = nullptr;
HINSTANCE     g_hInstance = nullptr;
HWND          g_hWnd = nullptr;
int           g_active = 1;
int           g_quit = 0;
int           g_backBufferLocked = 0;

char g_basePath[80]    = "\\";
char g_spritePath[80]  = "\\sprite\\";
char g_modelPath[80]   = "\\model\\";
char g_texturePath[80] = "\\texture\\";
char g_wavPath[80]     = "\\wav\\";
char g_bmpPath[80]     = "\\bmp\\";
char g_dataPath[80]    = "data\\";

// Frame timing globals
float g_frameDelta    = 1.0f;
int   g_framesDrawn   = 0;
int   g_framesSkipped = 0;
float g_brightness    = 1.0f;

// Setup & text globals (originally in winmain.cpp)
CTextRes g_shopText;
CTextRes g_libraryText;
CSetupValues g_setupData;
DWORD g_setupWizard = 0;
int   g_o = 0; // SingleDecal mode off (each sprite frame keeps its own GL texture)

// Audio & music globals
int  g_useSound = 1;
int  g_musicTrack = -1;
int  g_musicGroup = -1;
bool g_stopMusic = false;
char g_discDrive = 0;
bool g_discFound = true;
int  g_musicPlaying = 0;
CAdpcm g_adpcm;
IAMMultiMediaStream* g_mmStream = nullptr;

// Frame pacer state
static uint64_t s_frameIntervalNs = 1000000000ULL / 60ULL;
static uint64_t s_nextFrameNs     = 0;
static uint64_t s_lastFrameNs     = 0;
static int      s_frameSkip       = 1;
static int      s_skipCounter     = 0;

void PumpMessages() {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            g_quit = 1;
        } else if (ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            g_quit = 1;
        } else if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
            noah::input::onMouseWheel(ev.wheel.y);
        }
    }
}

int __fastcall InitWindow(HINSTANCE /*hInstance*/, int /*nCmdShow*/) {
    g_active = 1;
    g_quit = 0;
    return 1;
}

void ShutdownWindow() {}

void __fastcall SetFrameSkip(int skip) {
    s_frameSkip = (skip > 0) ? skip : 1;
}

void ResetFrameTimer() {
    uint64_t now = SDL_GetTicksNS();
    s_lastFrameNs = now;
    s_nextFrameNs = now + s_frameIntervalNs;
}

void __fastcall SetFrameRate(DWORD fps) {
    if (fps == 0) fps = 60;
    s_frameIntervalNs = 1000000000ULL / static_cast<uint64_t>(fps);
    ResetFrameTimer();
}

DWORD GetFrameElapsed() {
    uint64_t now = SDL_GetTicksNS();
    return static_cast<DWORD>((now - s_lastFrameNs) / 1000000ULL);
}

int WaitFrame() {
    PumpMessages();
    uint64_t now = SDL_GetTicksNS();
    if (s_nextFrameNs == 0) {
        s_nextFrameNs = now + s_frameIntervalNs;
        s_lastFrameNs = now;
    }
    if (now < s_nextFrameNs) {
        uint64_t waitNs = s_nextFrameNs - now;
        SDL_DelayNS(waitNs);
        now = SDL_GetTicksNS();
    }
    s_lastFrameNs = now;
    s_nextFrameNs += s_frameIntervalNs;
    if (now > s_nextFrameNs + s_frameIntervalNs * 4) {
        s_nextFrameNs = now + s_frameIntervalNs;
    }

    s_skipCounter++;
    if (s_skipCounter >= s_frameSkip) {
        s_skipCounter = 0;
        g_framesDrawn++;
        return 1;
    }
    g_framesSkipped++;
    return 0;
}

void StartupHook() {}

void __fastcall ShowError(const char* text) {
    std::fprintf(stderr, "[NOAH Error] %s\n", text ? text : "(null)");
}

void __fastcall ShowErrorF(const char* format, int value) {
    std::fprintf(stderr, "[NOAH Error] ");
    std::fprintf(stderr, format ? format : "%d", value);
    std::fprintf(stderr, "\n");
}

void __fastcall Trace(int /*value*/) {}

// --- Audio stubs (to be replaced with SDL3 audio in Step 4) ---
int InitDirectSound() { return 1; }
void ReleaseDirectSound() {}

CVoiceSet::CVoiceSet() {
    for (int i = 0; i < 5; ++i) m_buffers[i] = nullptr;
}
CVoiceSet::CVoiceSet(IDirectSoundBuffer*) : CVoiceSet() {}
CVoiceSet::~CVoiceSet() { Release(); }
int CVoiceSet::Create(int, void*, void*) { return 1; }
void CVoiceSet::Release() {
    for (int i = 0; i < 5; ++i) m_buffers[i] = nullptr;
}
void CVoiceSet::Play(int) {}
void CVoiceSet::PlayLooped() {}
void CVoiceSet::StopAll() {}

CMixer::CMixer(DWORD componentType) : m_max(65535), m_min(0), m_type(componentType), m_hMixer(nullptr) {
    std::memset(&m_control, 0, sizeof(m_control));
    m_control.Bounds.dwMaximum = 65535;
}
CMixer::~CMixer() = default;
DWORD CMixer::GetValue(int) { return 65535; }
void CMixer::SetValue(DWORD, DWORD) {}

CAdpcm::CAdpcm() {
    m_buffer = nullptr;
    m_created = 0;
    m_loopStart = m_end = m_lastPlay = m_wrapBase = m_write = m_loop = m_length = 0;
    m_channels = m_bytesPerSec = m_bufferSize = 0;
}
CAdpcm::~CAdpcm() { Close(); }
void CAdpcm::Close() {}
int CAdpcm::IsPlaying() { return 0; }
void CAdpcm::Play(int) {}
int CAdpcm::Load(const char*, int) { return 0; }
void CAdpcm::Stop() {}
void CAdpcm::Refill() {}
void CAdpcm::SetVolume(int) {}

bool __fastcall CheckMusicDisc(int) { return true; }
bool __fastcall CheckDvd(int) { return true; }
int __fastcall FindMusicFile(int, int) { return 0; }
void __fastcall PlayMusic(int group, int track) {
    g_musicGroup = group;
    g_musicTrack = track;
}
bool MusicWatchdog() { return true; }
void StopMusic() {
    g_musicPlaying = 0;
}

// --- Video / Movie stubs (to be replaced with LGPL FFmpeg in Step 5) ---
CAviDecal::CAviDecal() : m_width(0), m_height(0), m_texSurface(nullptr), m_sysSurface(nullptr), m_texture(nullptr) {
    std::memset(&m_desc, 0, sizeof(m_desc));
}
CAviDecal::~CAviDecal() = default;

CAviPlayer::CAviPlayer() {
    m_fps = 15;
    m_timer = 0;
    m_msPerFrame = 66;
    m_stream = nullptr;
    std::memset(&m_info, 0, sizeof(m_info));
    m_inBuf = nullptr;
    m_outBuf = nullptr;
    m_inSize = 0;
    m_stride = 0;
    m_hic = nullptr;
    m_inFormat = nullptr;
    m_outFormat = nullptr;
    m_playing = 0;
    m_frame = 0;
    m_length = 0;
}
CAviPlayer::~CAviPlayer() { Stop(); }
bool CAviPlayer::Open(const char*) { return false; }
void CAviPlayer::SetIndeoOptions() {}
void CALLBACK CAviPlayer::TimerProc(UINT, UINT, DWORD, DWORD, DWORD) {}
void CAviPlayer::Start() { m_playing = 0; m_frame = m_length; }
void CAviPlayer::Tick() {}
HRESULT CAviPlayer::DecodeFrame() { return S_OK; }
void CAviPlayer::Stop() { m_playing = 0; }

IMPLEMENT_FACTORY(CMovieFrame)

CMovieFrame::CMovieFrame()
    : m_videoStream(nullptr), m_ddStream(nullptr), m_sample(nullptr),
      m_40(0), m_surface(nullptr), m_surface4(nullptr) {}

CMovieFrame::~CMovieFrame() { Close(); }

void CMovieFrame::Begin() {
    C3dFrame::Begin();
}

void CMovieFrame::Run() {
    // Movie playback is not wired up yet; advance straight to the title screen.
    g_sceneManager.ChangeScene(std::string("title"));
}

void CMovieFrame::Play(const char*) {}
void CMovieFrame::Close() {}
