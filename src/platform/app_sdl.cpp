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
#include "platform/settings.h"
#include "platform/arctools_live.h"
#include "platform/dialogue_history.h"
#include "platform/actions.h"
#include <cstdio>
#include <cstring>

namespace noah::input {
void onMouseWheel(float y);
void onBackKey(bool down);
}

// App & window globals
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
IAMMultiMediaStream* g_mmStream = nullptr;

// Frame pacer state
static uint64_t s_frameIntervalNs = 1000000000ULL / 60ULL;
static uint64_t s_nextFrameNs     = 0;
static uint64_t s_lastFrameNs     = 0;
static int      s_frameSkip       = 1;
static int      s_skipCounter     = 0;

void PumpMessages() {
    noah::arctools::poll();
    RefreshPads();
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT) {
            g_quit = 1;
        } else if (ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            g_quit = 1;
        } else if (ev.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN) {
            noah::settings::current().fullscreen = true;
        } else if (ev.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN) {
            noah::settings::current().fullscreen = false;
        } else if (ev.type == SDL_EVENT_MOUSE_WHEEL) {
            noah::input::onMouseWheel(ev.wheel.y);
        } else if ((ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) &&
                   ev.key.scancode == SDL_SCANCODE_AC_BACK) {
            noah::input::onBackKey(ev.type == SDL_EVENT_KEY_DOWN);
        } else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
            bool altEnter = (ev.key.key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT) != 0);
            if (altEnter || ev.key.key == SDLK_F11) {
                if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
                    bool isFs = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != 0;
                    noah::settings::current().fullscreen = !isFs;
                    noah::settings::applyLive();
                    noah::settings::save();
                }
            } else if (ActionMatchesScancode(ACTION_SETTINGS, ev.key.scancode) &&
                       (ev.key.mod & (SDL_KMOD_ALT | SDL_KMOD_CTRL | SDL_KMOD_GUI)) == 0) {
                noah::settings::requestOverlayToggle();
            } else if (ActionMatchesScancode(ACTION_HISTORY, ev.key.scancode) &&
                       (ev.key.mod & (SDL_KMOD_ALT | SDL_KMOD_CTRL | SDL_KMOD_GUI)) == 0) {
                noah::dialogue::requestToggle();
            }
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
        // Re-pump events after sleeping so CMouse::Poll() sees the freshest
        // cursor position instead of one that is up to a full frame stale.
        PumpMessages();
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

// Audio backend (SDL3 SFX + IMA ADPCM music) lives in src/platform/audio_sdl.cpp.

// Video / Movie playback (CAviDecal, CAviPlayer, CMovieFrame) lives in src/render/video_ffmpeg.cpp.
