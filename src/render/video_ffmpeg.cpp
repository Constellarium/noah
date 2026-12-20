// video_ffmpeg.cpp - Cross-platform AVI/movie playback via dynamically linked
// LGPL FFmpeg (libavformat, libavcodec, libswscale, libswresample, libavutil).
//
// Implements:
//   - CAviDecal / CAviPlayer: in-game cutscene and macro AVI playback drawn
//     through CRC::DrawMovie into an OpenGL texture.
//   - CMovieFrame: full-screen intro movie (movie/arcturus.avi) before the
//     title screen, with audio playback via SDL3 and keyboard/mouse skip.

#define GL_GLEXT_PROTOTYPES
#include "Common.h"
#include "App.h"
#include "AviDecal.h"
#include "AviPlayer.h"
#include "Controller.h"
#include "Device.h"
#include "Input.h"
#include "MovieFrame.h"
#include "RC.h"
#include "SceneManager.h"
#include "render/render3d_gl.h"

#include <GL/gl.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef NOAH_HAVE_FFMPEG
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/imgutils.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}
#endif

extern int g_quit;

namespace noah {
std::string resolvePath(const char* rawPath, bool forWrite = false);
namespace audio {
SDL_AudioDeviceID getDevice();
float getMusicGain();
} // namespace audio
} // namespace noah

namespace {

inline IDirect3DTexture2* glToPtr(GLuint tex) {
    return reinterpret_cast<IDirect3DTexture2*>(static_cast<uintptr_t>(tex));
}

#ifdef NOAH_HAVE_FFMPEG

// Unscramble Arcturus's access-key-protected Indeo 5 (IV50) keyframes in place
// so stock FFmpeg decodes them without external codecs.
// Access key from CAviPlayer::SetIndeoOptions (0x015A2D75) yields LCG parameters
// k2 = 0x79F5, k3_init = (~0x015A2D75) >> 16 = 0xFEA5.
struct Iv50BitReader {
    const uint8_t* data;
    size_t bitLen;
    size_t bitPos = 0;

    bool read(int n, uint32_t& out) {
        if (n < 0 || n > 32 || bitPos + static_cast<size_t>(n) > bitLen) return false;
        uint32_t v = 0;
        for (int i = 0; i < n; ++i) {
            uint32_t b = (data[bitPos >> 3] >> (bitPos & 7)) & 1u;
            v |= (b << i);
            ++bitPos;
        }
        out = v;
        return true;
    }

    bool skip(size_t n) {
        if (bitPos + n > bitLen) return false;
        bitPos += n;
        return true;
    }

    void align() {
        if (bitPos & 7) bitPos = (bitPos + 7) & ~size_t(7);
    }
};

void unprotectIndeo5Packet(AVPacket* pkt) {
    if (!pkt || !pkt->data || pkt->size < 16) return;
    if ((pkt->data[0] & 0x1F) != 0x1F) return;
    if (((pkt->data[0] >> 5) & 7) != 0) return;  // INTRA frames only
    const uint8_t gopFlags = pkt->data[2];
    if ((gopFlags & 0x20) == 0) return;          // IVI5_IS_PROTECTED

    Iv50BitReader br{ pkt->data, static_cast<size_t>(pkt->size) * 8, 24 };
    uint32_t tmp = 0;
    uint32_t gopHdrSize = 0;
    if ((gopFlags & 0x01) && !br.read(16, gopHdrSize)) return;
    const size_t lockWordOff = br.bitPos >> 3;
    if (!br.skip(32)) return;  // lock_word
    if ((gopFlags & 0x40) && !br.skip(2)) return;

    uint32_t lumaLevels = 0, chromaLevels = 0, picSizeIdx = 0;
    if (!br.read(2, lumaLevels) || !br.read(1, chromaLevels) || !br.read(4, picSizeIdx)) return;
    if (picSizeIdx == 15 && !br.skip(26)) return;

    const uint32_t bandCounts[2] = { lumaLevels * 3u + 1u, chromaLevels * 3u + 1u };
    for (uint32_t nb : bandCounts) {
        for (uint32_t b = 0; b < nb; ++b) {
            if (!br.skip(3)) return;
            uint32_t transFlag = 0;
            if (!br.read(1, transFlag)) return;
            if (transFlag && !br.skip(2)) return;
            if (!br.skip(2)) return;
        }
    }
    if (gopFlags & 0x08) {
        if (!br.skip(3)) return;
        uint32_t colorFlag = 0;
        if (!br.read(1, colorFlag)) return;
        if (colorFlag && !br.skip(24)) return;
    }
    br.align();
    if (!br.skip(23)) return;
    uint32_t gopExtFlag = 0;
    if (!br.read(1, gopExtFlag)) return;
    if (gopExtFlag) {
        do {
            if (!br.read(16, tmp)) return;
        } while (tmp & 0x8000u);
    }
    br.align();

    uint32_t frameFlags = 0;
    if (!br.read(8, frameFlags)) return;
    size_t picHdrSizeOff = 0;
    uint32_t picHdrSize = 0;
    if (frameFlags & 0x01) {
        picHdrSizeOff = br.bitPos >> 3;
        if (!br.read(24, picHdrSize)) return;
    }
    if ((frameFlags & 0x10) && !br.skip(16)) return;
    if (frameFlags & 0x20) {
        uint32_t extLen = 0;
        do {
            if (!br.read(8, extLen)) return;
            if (!br.skip(static_cast<size_t>(extLen) * 8)) return;
        } while (extLen != 0);
    }
    if (frameFlags & 0x40) {
        uint32_t sel = 0;
        if (!br.read(3, sel)) return;
        if (sel == 7) {
            uint32_t numRows = 0;
            if (!br.read(4, numRows)) return;
            if (!br.skip(static_cast<size_t>(numRows) * 4)) return;
        }
    }
    if (!br.skip(3)) return;
    br.align();

    const size_t band0Off = br.bitPos >> 3;
    const size_t encOff = band0Off + 1 + ((frameFlags & 0x80) ? 3 : 0);
    if (encOff >= static_cast<size_t>(pkt->size)) return;

    if (av_packet_make_writable(pkt) < 0) return;
    uint8_t* data = pkt->data;

    // Decrypt first 64 bytes of band 0 (16-bit LE words).
    const size_t encLen = std::min<size_t>(64, static_cast<size_t>(pkt->size) - encOff) & ~size_t(1);
    uint16_t k3 = 0xFEA5u;
    constexpr uint16_t k2 = 0x79F5u;
    for (size_t i = 0; i < encLen; i += 2) {
        k3 = static_cast<uint16_t>(k3 * k2 + 1u);
        uint16_t w = static_cast<uint16_t>(data[encOff + i] | (data[encOff + i + 1] << 8));
        w ^= k3;
        data[encOff + i]     = static_cast<uint8_t>(w & 0xFFu);
        data[encOff + i + 1] = static_cast<uint8_t>(w >> 8);
    }

    if ((frameFlags & 0x01) && picHdrSize >= 4) {
        const uint32_t newSize = picHdrSize - 4;
        data[picHdrSizeOff]     = static_cast<uint8_t>(newSize & 0xFFu);
        data[picHdrSizeOff + 1] = static_cast<uint8_t>((newSize >> 8) & 0xFFu);
        data[picHdrSizeOff + 2] = static_cast<uint8_t>((newSize >> 16) & 0xFFu);
    }
    if ((gopFlags & 0x01) && gopHdrSize >= 4) {
        const uint16_t newSize = static_cast<uint16_t>(gopHdrSize - 4);
        data[3] = static_cast<uint8_t>(newSize & 0xFFu);
        data[4] = static_cast<uint8_t>(newSize >> 8);
    }
    data[2] &= static_cast<uint8_t>(~0x20u);

    std::memmove(data + lockWordOff, data + lockWordOff + 4,
                 static_cast<size_t>(pkt->size) - (lockWordOff + 4));
    pkt->size -= 4;
    std::memset(data + pkt->size, 0, 4);
}

struct FfmpegVideoDecoder {
    AVFormatContext* fmtCtx = nullptr;
    AVCodecContext*  videoCtx = nullptr;
    AVCodecContext*  audioCtx = nullptr;
    SwsContext*      swsCtx = nullptr;
    SwrContext*      swrCtx = nullptr;
    AVPacket*        pkt = nullptr;
    AVFrame*         vFrame = nullptr;
    AVFrame*         aFrame = nullptr;
    SDL_AudioStream* audioStream = nullptr;
    int              videoStream = -1;
    int              audioStreamIdx = -1;
    int              width = 0;
    int              height = 0;
    double           fps = 15.0;
    double           timeBase = 0.0;
    int64_t          startPts = AV_NOPTS_VALUE;
    int              totalFrames = 0;
    int              decodedFrames = 0;
    bool             eof = false;
    bool             flushing = false;
    bool             texAllocated = false;
    GLuint           tex = 0;
    std::vector<uint8_t> rgba;
    std::vector<int16_t> audioPcm;

    ~FfmpegVideoDecoder() { close(); }

    bool open(const char* rawPath, bool enableAudio) {
        close();
        if (!rawPath || !*rawPath) return false;
        std::string resolved = noah::resolvePath(rawPath, false);
        if (resolved.empty()) return false;

        int err = avformat_open_input(&fmtCtx, resolved.c_str(), nullptr, nullptr);
        if (err < 0) {
            char errBuf[128]{};
            av_strerror(err, errBuf, sizeof(errBuf));
            std::fprintf(stderr, "[NOAH video] Failed to open '%s' (resolved '%s'): %s\n",
                         rawPath, resolved.c_str(), errBuf);
            return false;
        }
        if ((err = avformat_find_stream_info(fmtCtx, nullptr)) < 0) {
            char errBuf[128]{};
            av_strerror(err, errBuf, sizeof(errBuf));
            std::fprintf(stderr, "[NOAH video] Failed to read stream info for '%s': %s\n",
                         resolved.c_str(), errBuf);
            close();
            return false;
        }

        const AVCodec* vDec = nullptr;
        videoStream = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, &vDec, 0);
        if (videoStream < 0 || !vDec) {
            std::fprintf(stderr, "[NOAH video] No supported video decoder for '%s'\n",
                         resolved.c_str());
            close();
            return false;
        }

        AVStream* st = fmtCtx->streams[videoStream];
        videoCtx = avcodec_alloc_context3(vDec);
        if (!videoCtx ||
            avcodec_parameters_to_context(videoCtx, st->codecpar) < 0 ||
            (err = avcodec_open2(videoCtx, vDec, nullptr)) < 0) {
            char errBuf[128]{};
            av_strerror(err, errBuf, sizeof(errBuf));
            std::fprintf(stderr, "[NOAH video] Failed to open video decoder '%s' for '%s': %s\n",
                         vDec->name ? vDec->name : "unknown", resolved.c_str(), errBuf);
            close();
            return false;
        }

        width = videoCtx->width;
        height = videoCtx->height;
        if (width <= 0 || height <= 0) {
            close();
            return false;
        }

        AVRational fr = st->avg_frame_rate;
        if (fr.num <= 0 || fr.den <= 0) fr = st->r_frame_rate;
        if (fr.num > 0 && fr.den > 0) {
            fps = av_q2d(fr);
            if (fps < 1.0 || fps > 240.0) fps = 15.0;
        } else {
            fps = 15.0;
        }

        timeBase = av_q2d(st->time_base);
        startPts = st->start_time;

        if (st->nb_frames > 0 && st->nb_frames < INT_MAX) {
            totalFrames = static_cast<int>(st->nb_frames);
        } else if (fmtCtx->duration > 0) {
            double durSec = static_cast<double>(fmtCtx->duration) / static_cast<double>(AV_TIME_BASE);
            int est = static_cast<int>(durSec * fps + 0.5);
            totalFrames = (est > 0) ? est : INT_MAX;
        } else {
            totalFrames = INT_MAX;
        }

        // Optional audio stream for full-screen movies (CMovieFrame)
        if (enableAudio) {
            const AVCodec* aDec = nullptr;
            audioStreamIdx = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_AUDIO, -1, -1, &aDec, 0);
            if (audioStreamIdx >= 0 && aDec) {
                AVStream* ast = fmtCtx->streams[audioStreamIdx];
                audioCtx = avcodec_alloc_context3(aDec);
                if (audioCtx &&
                    avcodec_parameters_to_context(audioCtx, ast->codecpar) >= 0 &&
                    avcodec_open2(audioCtx, aDec, nullptr) >= 0) {
                    AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
                    if (swr_alloc_set_opts2(&swrCtx,
                                            &outLayout, AV_SAMPLE_FMT_S16, 44100,
                                            &audioCtx->ch_layout, audioCtx->sample_fmt, audioCtx->sample_rate,
                                            0, nullptr) >= 0 &&
                        swr_init(swrCtx) >= 0) {
                        SDL_AudioDeviceID dev = noah::audio::getDevice();
                        if (dev) {
                            SDL_AudioSpec spec{SDL_AUDIO_S16LE, 2, 44100};
                            audioStream = SDL_CreateAudioStream(&spec, nullptr);
                            if (audioStream) {
                                SDL_SetAudioStreamGain(audioStream, noah::audio::getMusicGain());
                                SDL_BindAudioStream(dev, audioStream);
                            }
                        }
                    }
                }
            }
        }

        pkt = av_packet_alloc();
        vFrame = av_frame_alloc();
        aFrame = av_frame_alloc();
        if (!pkt || !vFrame || !aFrame) {
            close();
            return false;
        }

        rgba.resize(static_cast<size_t>(width) * height * 4, 0);
        glActiveTexture(GL_TEXTURE0);
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        texAllocated = false;

        std::fprintf(stderr, "[NOAH video] Opened '%s' (%dx%d @ %.2f fps, audio=%s)\n",
                     resolved.c_str(), width, height, fps, audioStream ? "on" : "off");
        return true;
    }

    void drainAudioPackets() {
        if (!audioCtx || !swrCtx || !audioStream) return;
        while (avcodec_receive_frame(audioCtx, aFrame) == 0) {
            int outSamples = swr_get_out_samples(swrCtx, aFrame->nb_samples);
            if (outSamples > 0) {
                audioPcm.resize(static_cast<size_t>(outSamples) * 2);
                uint8_t* outBuf[1] = { reinterpret_cast<uint8_t*>(audioPcm.data()) };
                int converted = swr_convert(swrCtx, outBuf, outSamples,
                                            const_cast<const uint8_t**>(aFrame->extended_data),
                                            aFrame->nb_samples);
                if (converted > 0) {
                    SDL_PutAudioStreamData(audioStream, audioPcm.data(),
                                           converted * 2 * static_cast<int>(sizeof(int16_t)));
                }
            }
            av_frame_unref(aFrame);
        }
    }

    bool decodeNextFrame(double& outPtsSec) {
        if (!fmtCtx || !videoCtx || eof) return false;

        while (true) {
            int ret = avcodec_receive_frame(videoCtx, vFrame);
            if (ret == 0) {
                uploadFrame();
                int64_t ts = vFrame->best_effort_timestamp;
                if (ts != AV_NOPTS_VALUE && timeBase > 0.0) {
                    if (startPts == AV_NOPTS_VALUE) startPts = ts;
                    outPtsSec = static_cast<double>(ts - startPts) * timeBase;
                } else {
                    outPtsSec = static_cast<double>(decodedFrames) / fps;
                }
                ++decodedFrames;
                av_frame_unref(vFrame);
                return true;
            }
            if (ret == AVERROR_EOF) {
                eof = true;
                return false;
            }
            if (ret != AVERROR(EAGAIN)) {
                eof = true;
                return false;
            }

            if (flushing) {
                eof = true;
                return false;
            }

            int r = av_read_frame(fmtCtx, pkt);
            if (r < 0) {
                avcodec_send_packet(videoCtx, nullptr);
                if (audioCtx) {
                    avcodec_send_packet(audioCtx, nullptr);
                    drainAudioPackets();
                }
                flushing = true;
                continue;
            }

            if (pkt->stream_index == videoStream) {
                if (videoCtx->codec_id == AV_CODEC_ID_INDEO5) {
                    unprotectIndeo5Packet(pkt);
                }
                avcodec_send_packet(videoCtx, pkt);
            } else if (audioCtx && pkt->stream_index == audioStreamIdx) {
                if (avcodec_send_packet(audioCtx, pkt) >= 0) {
                    drainAudioPackets();
                }
            }
            av_packet_unref(pkt);
        }
    }

    void uploadFrame() {
        AVPixelFormat srcFmt = static_cast<AVPixelFormat>(vFrame->format);
        if (!swsCtx) {
            swsCtx = sws_getContext(width, height, srcFmt,
                                    width, height, AV_PIX_FMT_RGBA,
                                    SWS_BILINEAR, nullptr, nullptr, nullptr);
        }
        if (!swsCtx) return;

        uint8_t* dstData[4] = { rgba.data(), nullptr, nullptr, nullptr };
        int dstLinesize[4] = { width * 4, 0, 0, 0 };
        sws_scale(swsCtx, vFrame->data, vFrame->linesize, 0, height, dstData, dstLinesize);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (!texAllocated) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            texAllocated = true;
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void close() {
        if (audioStream) { SDL_DestroyAudioStream(audioStream); audioStream = nullptr; }
        if (swrCtx) { swr_free(&swrCtx); }
        if (swsCtx) { sws_freeContext(swsCtx); swsCtx = nullptr; }
        if (vFrame) { av_frame_free(&vFrame); }
        if (aFrame) { av_frame_free(&aFrame); }
        if (pkt) { av_packet_free(&pkt); }
        if (audioCtx) { avcodec_free_context(&audioCtx); }
        if (videoCtx) { avcodec_free_context(&videoCtx); }
        if (fmtCtx) { avformat_close_input(&fmtCtx); }
        if (tex) {
            if (glIsTexture(tex)) glDeleteTextures(1, &tex);
            tex = 0;
        }
        texAllocated = false;
        rgba.clear();
        audioPcm.clear();
        videoStream = -1;
        audioStreamIdx = -1;
        width = 0;
        height = 0;
        decodedFrames = 0;
        totalFrames = 0;
        eof = false;
        flushing = false;
        startPts = AV_NOPTS_VALUE;
    }
};

struct AviPlayerState {
    FfmpegVideoDecoder decoder;
    uint64_t startTicksMs = 0;
    double   lastPtsSec = -1.0;
};

std::unordered_map<CAviPlayer*, std::unique_ptr<AviPlayerState>> s_aviStates;
std::unordered_map<CMovieFrame*, std::unique_ptr<FfmpegVideoDecoder>> s_movieDecoders;

#endif // NOAH_HAVE_FFMPEG

} // namespace

// --- CAviDecal ---

CAviDecal::CAviDecal()
    : m_width(0), m_height(0), m_texSurface(nullptr), m_sysSurface(nullptr), m_texture(nullptr) {
    std::memset(&m_desc, 0, sizeof(m_desc));
}

CAviDecal::~CAviDecal() = default;

HRESULT CAviDecal::Create(int width, int height) {
    m_width = width;
    m_height = height;
    return S_OK;
}

void CAviDecal::Upload() {}

void CAviDecal::Release() {
    m_texture = nullptr;
    m_width = 0;
    m_height = 0;
}

// --- CAviPlayer ---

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

CAviPlayer::~CAviPlayer() {
    Stop();
}

bool CAviPlayer::Open(const char* file) {
    Stop();
#ifdef NOAH_HAVE_FFMPEG
    auto state = std::make_unique<AviPlayerState>();
    if (!state->decoder.open(file, false)) {
        return false;
    }

    m_fps = std::max(1, static_cast<int>(state->decoder.fps + 0.5));
    m_msPerFrame = std::max<UINT>(1, static_cast<UINT>(1000.0 / state->decoder.fps));
    m_length = state->decoder.totalFrames;
    m_frame = 0;
    m_playing = 0;

    double pts = 0.0;
    if (state->decoder.decodeNextFrame(pts)) {
        state->lastPtsSec = pts;
        m_left.m_width = state->decoder.width;
        m_left.m_height = state->decoder.height;
        m_left.m_texture = glToPtr(state->decoder.tex);
        m_right.m_texture = nullptr;
    } else {
        std::fprintf(stderr, "[NOAH video] Failed to decode first frame of '%s'\n", file ? file : "");
        return false;
    }

    s_aviStates[this] = std::move(state);
    return true;
#else
    std::fprintf(stderr, "[NOAH video] Built without FFmpeg; skipping '%s'\n", file ? file : "");
    return false;
#endif
}

void CAviPlayer::SetIndeoOptions() {}

void CALLBACK CAviPlayer::TimerProc(UINT, UINT, DWORD, DWORD, DWORD) {}

void CAviPlayer::Start() {
#ifdef NOAH_HAVE_FFMPEG
    auto it = s_aviStates.find(this);
    if (it != s_aviStates.end() && it->second) {
        it->second->startTicksMs = SDL_GetTicks();
        m_playing = 1;
        m_frame = 0;
        return;
    }
#endif
    m_playing = 0;
    m_frame = m_length;
}

void CAviPlayer::Tick() {}

HRESULT CAviPlayer::DecodeFrame() {
#ifdef NOAH_HAVE_FFMPEG
    auto it = s_aviStates.find(this);
    if (it == s_aviStates.end() || !it->second || !m_playing) {
        return S_OK;
    }
    AviPlayerState* st = it->second.get();
    double elapsedSec = static_cast<double>(SDL_GetTicks() - st->startTicksMs) / 1000.0;

    while (st->lastPtsSec < elapsedSec) {
        double nextPts = st->lastPtsSec;
        if (!st->decoder.decodeNextFrame(nextPts)) {
            m_frame = m_length;
            m_playing = 0;
            return S_OK;
        }
        st->lastPtsSec = nextPts;
        m_frame = st->decoder.decodedFrames;
    }
    m_left.m_texture = glToPtr(st->decoder.tex);
    m_right.m_texture = nullptr;
#endif
    return S_OK;
}

void CAviPlayer::Stop() {
#ifdef NOAH_HAVE_FFMPEG
    s_aviStates.erase(this);
#endif
    m_left.m_texture = nullptr;
    m_right.m_texture = nullptr;
    m_playing = 0;
}

// --- CMovieFrame ---

IMPLEMENT_FACTORY(CMovieFrame)

CMovieFrame::CMovieFrame()
    : m_videoStream(nullptr), m_ddStream(nullptr), m_sample(nullptr),
      m_40(0), m_surface(nullptr), m_surface4(nullptr) {}

CMovieFrame::~CMovieFrame() {
    Close();
}

void CMovieFrame::Begin() {
    C3dFrame::Begin();
}

void CMovieFrame::Play(const char* file) {
    Close();
#ifdef NOAH_HAVE_FFMPEG
    auto dec = std::make_unique<FfmpegVideoDecoder>();
    if (dec->open(file, true)) {
        s_movieDecoders[this] = std::move(dec);
    }
#else
    std::fprintf(stderr, "[NOAH video] Built without FFmpeg; skipping '%s'\n", file ? file : "");
#endif
}

void CMovieFrame::Close() {
#ifdef NOAH_HAVE_FFMPEG
    s_movieDecoders.erase(this);
#endif
}

void CMovieFrame::Run() {
    Play("movie/arcturus.avi");
#ifdef NOAH_HAVE_FFMPEG
    auto it = s_movieDecoders.find(this);
    if (it != s_movieDecoders.end() && it->second) {
        FfmpegVideoDecoder* dec = it->second.get();
        double ptsSec = 0.0;
        if (dec->decodeNextFrame(ptsSec)) {
            uint64_t startTicksMs = SDL_GetTicks();
            bool hasFrame = true;
            double nextPts = ptsSec;

            while (!g_quit) {
                PumpMessages();
                g_pads.Update();
                g_mouse.Poll();

                if (g_quit ||
                    IsKeyDown(VK_ESCAPE) ||
                    IsKeyDown(VK_RETURN) ||
                    (g_keyPad && (g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED ||
                                  g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED)) ||
                    g_mouse.GetLeftButton() == KEY_PRESSED) {
                    break;
                }

                double elapsedSec = static_cast<double>(SDL_GetTicks() - startTicksMs) / 1000.0;
                if (elapsedSec >= nextPts) {
                    CRC* rcObj = m_rc ? m_rc : g_h.GetRC();
                    int vw = (rcObj && rcObj->m_width > 0) ? rcObj->m_width : 640;
                    int vh = (rcObj && rcObj->m_height > 0) ? rcObj->m_height : 480;
                    if (rcObj) rcObj->BeginScene();
                    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                    glClear(GL_COLOR_BUFFER_BIT);
                    if (rcObj) {
                        RECT rc{0, 0, vw, vh};
                        rcObj->DrawMovie(&rc, glToPtr(dec->tex), nullptr, 1.0f, 0xFFFFFF);
                        rcObj->EndScene();
                    }
                    g_h.ShowFrame();

                    hasFrame = dec->decodeNextFrame(nextPts);
                    if (!hasFrame) break;
                } else {
                    SDL_Delay(4);
                }
            }
        } else {
            std::fprintf(stderr, "[NOAH video] Failed to decode first frame of movie/arcturus.avi\n");
        }
    }
    Close();
#endif
    g_sceneManager.ChangeScene(std::string("title"));
}
