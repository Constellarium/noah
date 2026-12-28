#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "Device.h"
#include "RC.h"
#include "Texture.h"
#include "Sprite.h"
#include "ActRes.h"
#include "BitmapRes.h"
#include "GameData.h"
#include "platform/platform.h"
#include "render/render3d_gl.h"
#include "Input.h"
#include "ResMgr.h"
#include "platform/settings.h"
#include "platform/edition.h"
#include "platform/bindings.h"
#include "platform/actions.h"
#include "platform/dialogue_history.h"
extern int g_uiLeft;
extern int g_uiTop;
extern void DrawDialogFrame(CRC* rc, int x, int y, int width, int height, int style,
                            DWORD colour, int zWrite);
#include "render/gl_loader.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

// --- Globals required by core game modules ---
C3dDevice      g_h;
DWORD          g_bitCount = 16;
DWORD          g_bBitMask = 0x001F;
DWORD          g_gBitMask = 0x07E0;
DWORD          g_e        = 0xF800;
DWORD          g_f        = 0;
DDSURFACEDESC2 g_g;
int            g_zBufferEnabled = 1;
int            g_facesDrawn = 0;

WORD* g_pixels = nullptr;
int   g_pitch  = 640;

int  g_charWidths[128] = {0};
BYTE g_glyphs2[0x76FA88] = {0};
BYTE g_glyphsHanja[0x182A60] = {0};
BYTE g_glyphsArcfont[0xB9E38] = {0};
BYTE g_glyphsJamo[0x75B4] = {0};
BYTE g_glyphs1[0x8700]   = {0};

int   g_fogMode    = 0;
int   g_fogEnabled = 0;
DWORD g_fogColor   = 0xFFFFFFFF;
float g_fogDensity = 0.33f;
float g_fogStart   = 0.0f;
float g_fogEnd     = 1.0f;
extern int g_noahSpriteFilter;

// --- OpenGL 3.3 Core 2D quad/line/font pipeline ---
namespace noah::gl {

GLuint uploadRGBA(const uint8_t* rgba, int w, int h, bool linear = true, bool repeat = false);
void   deleteTexture(GLuint tex);

static void unpackARGB(DWORD argb, float& r, float& g, float& b, float& a) {
    a = static_cast<float>((argb >> 24) & 0xFF) / 255.0f;
    r = static_cast<float>((argb >> 16) & 0xFF) / 255.0f;
    g = static_cast<float>((argb >> 8) & 0xFF) / 255.0f;
    b = static_cast<float>(argb & 0xFF) / 255.0f;
}

static void drawQuad4(GLuint tex,
                      float x0, float y0, float x1, float y1,
                      float x2, float y2, float x3, float y3,
                      float u0, float v0, float u1, float v1,
                      float r, float g, float b, float a, bool additive = false) {
    Vertex2D verts[6] = {
        {x0, y0, u0, v0, r, g, b, a},
        {x1, y1, u1, v0, r, g, b, a},
        {x2, y2, u1, v1, r, g, b, a},
        {x0, y0, u0, v0, r, g, b, a},
        {x2, y2, u1, v1, r, g, b, a},
        {x3, y3, u0, v1, r, g, b, a},
    };
    draw2DPrimitives(GL_TRIANGLES, tex, verts, 6, additive,
                     noah::settings::current().spriteFilter == noah::FilterMode::Linear);
}

static void drawQuad(GLuint tex, float x0, float y0, float x1, float y1,
                     float u0, float v0, float u1, float v1,
                     float r, float g, float b, float a, bool additive = false) {
    drawQuad4(tex, x0, y0, x1, y0, x1, y1, x0, y1, u0, v0, u1, v1, r, g, b, a, additive);
}

static void drawTriangle2D(const CScreenVertex* v) {
    Vertex2D verts[3];
    for (int i = 0; i < 3; ++i) {
        float r, g, b, a;
        unpackARGB(v[i].color, r, g, b, a);
        verts[i] = {v[i].sx, v[i].sy, 0.0f, 0.0f, r, g, b, a};
    }
    draw2DPrimitives(GL_TRIANGLES, 0, verts, 3, false, false);
}

void drawFullscreenTexture(GLuint tex, int w, int h) {
    drawQuad(tex, 0.0f, 0.0f, static_cast<float>(w > 0 ? w : 640), static_cast<float>(h > 0 ? h : 480), 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, false);
}

static void drawLine2D(float x0, float y0, float x1, float y1, DWORD color) {
    float r, g, b, a;
    unpackARGB(color, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    Vertex2D verts[2] = {
        {x0, y0, 0.0f, 0.0f, r, g, b, a},
        {x1, y1, 0.0f, 0.0f, r, g, b, a},
    };
    draw2DPrimitives(GL_LINES, 0, verts, 2, false, false);
}

// Per-glyph texture cache for native bitmap font rendering
static std::unordered_map<uint32_t, GLuint> s_glyphCache;

static void drawGlyphBitmap(uint32_t cacheKey, int x, int y, int w, int h,
                            const uint8_t* alphaBuf,
                            int r, int g, int b, int clip, int screenH) {
    if (w <= 0 || h <= 0) return;

    int clipTop = 0;
    if (clip) {
        clipTop = (screenH - 0x75) - y;
        if (clipTop >= h) return;
        if (clipTop < 0) clipTop = 0;
    }

    GLuint tex = 0;
    auto it = s_glyphCache.find(cacheKey);
    if (it != s_glyphCache.end() && glIsTexture(it->second)) {
        tex = it->second;
    } else {
        if (!alphaBuf) return;
        std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4, 0);
        for (int yy = 0; yy < h; ++yy) {
            for (int xx = 0; xx < w; ++xx) {
                uint8_t aa = alphaBuf[yy * w + xx];
                size_t idx = (static_cast<size_t>(yy) * w + xx) * 4;
                rgba[idx + 0] = 255;
                rgba[idx + 1] = 255;
                rgba[idx + 2] = 255;
                rgba[idx + 3] = aa;
            }
        }
        tex = uploadRGBA(rgba.data(), w, h, false, false);
        if (!tex) return;
        s_glyphCache[cacheKey] = tex;
    }

    float v0 = static_cast<float>(clipTop) / static_cast<float>(h);
    drawQuad(tex,
             static_cast<float>(x), static_cast<float>(y + clipTop),
             static_cast<float>(x + w), static_cast<float>(y + h),
             0.0f, v0, 1.0f, 1.0f,
             static_cast<float>(r) / 255.0f,
             static_cast<float>(g) / 255.0f,
             static_cast<float>(b) / 255.0f,
             1.0f, false);
}

bool glyphTextureCached(uint32_t cacheKey) {
    auto it = s_glyphCache.find(cacheKey);
    return it != s_glyphCache.end() && glIsTexture(it->second);
}

} // namespace noah::gl

static inline GLuint ptrToGL(IDirect3DTexture2* p) {
    return static_cast<GLuint>(reinterpret_cast<uintptr_t>(p));
}

// --- Native Bitmap Font Loaders ---
void __fastcall LoadDoubleByteFont(const char* name) {
    CDataFile file;
    if (!file.Open(name, 0)) {
        std::fprintf(stderr, "[NOAH] Warning: could not open double-byte font '%s'\n", name ? name : "");
        return;
    }
    if (noah::editionKorean()) {
        file.Read(g_glyphsArcfont, sizeof(g_glyphsArcfont));
        file.Close();
        CDataFile jamo;
        if (jamo.Open("font\\jamo.fnt", 0)) {
            jamo.Read(g_glyphsJamo, sizeof(g_glyphsJamo));
            jamo.Close();
        }
        return;
    }
    file.Read(g_glyphs2, noah::editionChina() ? 0x76FA88 : 0x7389A8);
    file.Close();
}

void __fastcall LoadHanjaFont(const char* name) {
    CDataFile file;
    if (!file.Open(name, 0)) {
        std::fprintf(stderr, "[NOAH] Warning: could not open hanja font '%s'\n", name ? name : "");
        return;
    }
    file.Read(g_glyphsHanja, sizeof(g_glyphsHanja));
    file.Close();
}

void __fastcall LoadSingleByteFont(const char* name) {
    CDataFile file;
    if (!file.Open(name, 0)) {
        std::fprintf(stderr, "[NOAH] Warning: could not open single-byte font '%s'\n", name ? name : "");
        return;
    }
    file.Read(g_glyphs1, sizeof(g_glyphs1));
    file.Read(g_charWidths, sizeof(g_charWidths));
    file.Close();
}

int __fastcall GetStringWidth(const char* text) {
    if (!text) return 0;
    int w = 0;
    while (*text) {
        BYTE c = static_cast<BYTE>(*text++);
        if (c & 0x80) {
            if (*text) text++;
            w += (noah::editionKorean() || noah::editionChina()) ? 17 : 15;
        } else if (c == '&') {
            if (*text) text++;
        } else {
            w += g_charWidths[c & 0x7F];
        }
    }
    return w;
}

// --- C3dDevice ---
C3dDevice::C3dDevice() {
    m_hWnd = nullptr;
    m_dwRenderWidth = 640;
    m_dwRenderHeight = 480;
    m_rcScreenRect = {0, 0, 640, 480};
    m_rcViewportRect = {0, 0, 640, 480};
    m_pddsFrontBuffer = nullptr;
    m_pddsBackBuffer = nullptr;
    m_pddsRenderTarget = nullptr;
    m_pddsZBuffer = nullptr;
    m_pd3dDevice = nullptr;
    m_pvViewport = nullptr;
    m_pDD = nullptr;
    m_pD3D = nullptr;
    std::memset(&m_ddDeviceDesc, 0, sizeof(m_ddDeviceDesc));
    m_dwDeviceMemType = 0;
    std::memset(&m_ddpfZBuffer, 0, sizeof(m_ddpfZBuffer));
    m_bIsFullscreen = FALSE;
}

C3dDevice::~C3dDevice() { Release(); }

HRESULT C3dDevice::Init(HWND hWnd, GUID*, GUID*, DDSURFACEDESC2* mode, DWORD flags) {
    m_hWnd = hWnd;
    m_dwRenderWidth = (mode && mode->dwWidth) ? mode->dwWidth : 640;
    m_dwRenderHeight = (mode && mode->dwHeight) ? mode->dwHeight : 480;
    m_rcScreenRect = {0, 0, static_cast<LONG>(m_dwRenderWidth), static_cast<LONG>(m_dwRenderHeight)};
    m_rcViewportRect = m_rcScreenRect;
    m_bIsFullscreen = (flags & D3DFW_FULLSCREEN) ? TRUE : FALSE;
    return S_OK;
}

HRESULT C3dDevice::Release() { return S_OK; }

HRESULT C3dDevice::ShowFrame() {
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GL_SwapWindow(win);
        if (noah::settings::current().vsync) {
            glFinish();
        }
    }
    return S_OK;
}

HRESULT C3dDevice::RestoreSurfaces() { return S_OK; }
HRESULT C3dDevice::FlipToGDISurface(BOOL) { return S_OK; }
HRESULT C3dDevice::ChangeRenderTarget(IDirectDrawSurface4*) { return S_OK; }

HRESULT C3dDevice::ClearViewport() {
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return S_OK;
}

HRESULT C3dDevice::ClearZBuffer() {
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    return S_OK;
}

CRC* C3dDevice::GetRC() {
    auto* rc = new CRC565();
    int w = static_cast<int>(m_dwRenderWidth ? m_dwRenderWidth : 640);
    int h = static_cast<int>(m_dwRenderHeight ? m_dwRenderHeight : 480);
    rc->SetSize(w, h);
    return rc;
}

void C3dDevice::DeleteRC(CRC* rc) {
    delete rc;
}

void PrepareMessageBox() {}

// --- CRC ---
static void clearViewportMargins(int fbW, int fbH, int vx, int vy, int vw, int vh) {
    if (vx <= 0 && vy <= 0 && vw >= fbW && vh >= fbH) return;
    glEnable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    if (vx > 0) {
        glScissor(0, 0, vx, fbH);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    int rightX = vx + vw;
    if (rightX < fbW) {
        glScissor(rightX, 0, fbW - rightX, fbH);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (vy > 0) {
        glScissor(0, 0, fbW, vy);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    int topY = vy + vh;
    if (topY < fbH) {
        glScissor(0, topY, fbW, fbH - topY);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glDisable(GL_SCISSOR_TEST);
}

int CRC::BeginScene() {
    int w = 640, h = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &w, &h);
    }
    int vx = 0, vy = 0, vw = w, vh = h;
    noah::settings::computeViewport(w, h, vx, vy, vw, vh);

    int lw = 640, lh = 480;
    noah::settings::computeLogicalResolution(vw, vh, lw, lh);
    if (m_width != lw || m_height != lh) {
        SetSize(lw, lh);
        g_uiLeft     = m_halfWidth - 320;
        g_uiTop      = m_halfHeight - 240;
        g_h.m_dwRenderWidth  = static_cast<DWORD>(lw);
        g_h.m_dwRenderHeight = static_cast<DWORD>(lh);
    }
    noah::gl::setScreenSize2D(static_cast<float>(m_width), static_cast<float>(m_height));

    clearViewportMargins(w, h, vx, vy, vw, vh);
    glViewport(vx, vy, vw, vh);
    g_facesDrawn = 0;
    return 1;
}

void CRC::EndScene() {}

void CRC::Clear(int clearColor) {
    int w = 640, h = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &w, &h);
    }
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, w, h);
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    if (clearColor) glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    else glClear(GL_DEPTH_BUFFER_BIT);
    int vx = 0, vy = 0, vw = w, vh = h;
    noah::settings::computeViewport(w, h, vx, vy, vw, vh);
    glViewport(vx, vy, vw, vh);
}

static GLuint s_battleFrameTex = 0;
static bool s_battleFrameValid = false;

static void captureBattleFrame() {
    int fbW = 640, fbH = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    int vx = 0, vy = 0, vw = fbW, vh = fbH;
    noah::settings::computeViewport(fbW, fbH, vx, vy, vw, vh);
    if (vw <= 0 || vh <= 0) {
        return;
    }
    if (!s_battleFrameTex) {
        glGenTextures(1, &s_battleFrameTex);
    }
    glBindTexture(GL_TEXTURE_2D, s_battleFrameTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glReadBuffer(GL_BACK);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vx, vy, vw, vh, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    s_battleFrameValid = true;
}

static GLuint s_controlsBg = 0;

static void captureOverlayBackground(GLuint& bgTex) {
    int fbW = 640, fbH = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    int vx = 0, vy = 0, vw = fbW, vh = fbH;
    noah::settings::computeViewport(fbW, fbH, vx, vy, vw, vh);
    if (vw <= 0 || vh <= 0) {
        return;
    }
    if (!bgTex) {
        glGenTextures(1, &bgTex);
    }
    glBindTexture(GL_TEXTURE_2D, bgTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // GL_RGB: the default framebuffer has no alpha, and OpenGL ES rejects
    // copying more components than the source has.
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vx, vy, vw, vh, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

struct OverlayBackgroundKey {
    noah::FilterMode textureFilter;
    noah::FilterMode spriteFilter;
    bool fogEnabled;
    bool fullscreen;
    int monitor;
    noah::AspectRatio aspect;
    int windowWidth;
    int windowHeight;
    int uiScale;
    int fbW;
    int fbH;
};

static OverlayBackgroundKey overlayBackgroundKey() {
    const noah::Settings& s = noah::settings::current();
    OverlayBackgroundKey key{};
    key.textureFilter = s.textureFilter;
    key.spriteFilter = s.spriteFilter;
    key.fogEnabled = s.fogEnabled;
    key.fullscreen = s.fullscreen;
    key.monitor = s.monitor;
    key.aspect = s.aspect;
    key.windowWidth = s.windowWidth;
    key.windowHeight = s.windowHeight;
    key.uiScale = s.uiScale;
    key.fbW = 0;
    key.fbH = 0;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &key.fbW, &key.fbH);
    }
    return key;
}

static bool overlayBackgroundChanged(const OverlayBackgroundKey& a, const OverlayBackgroundKey& b) {
    return a.textureFilter != b.textureFilter || a.spriteFilter != b.spriteFilter
        || a.fogEnabled != b.fogEnabled || a.fullscreen != b.fullscreen
        || a.monitor != b.monitor || a.aspect != b.aspect
        || a.windowWidth != b.windowWidth || a.windowHeight != b.windowHeight
        || a.uiScale != b.uiScale || a.fbW != b.fbW || a.fbH != b.fbH;
}

static void runSettingsOverlay(CRC* rc) {
    noah::settings::setOverlayActive(true);

    // Snapshot the current rendered game viewport so the frozen scene stays behind the dialog.
    GLuint bgTex = 0;
    captureOverlayBackground(bgTex);
    OverlayBackgroundKey backgroundKey = overlayBackgroundKey();

    noah::settings::PanelState state;
    const int pw = 460, ph = 380;
    while (!g_quit) {
        WaitFrame();
        if (g_quit || noah::settings::consumeOverlayToggle()) {
            break;
        }
        g_mouse.Poll();
        int px = g_uiLeft + 90;
        int py = g_uiTop + 56;
        if (noah::settings::updatePanel(state, px, py, pw, ph, true, true, true)) {
            break;
        }

        OverlayBackgroundKey nowKey = overlayBackgroundKey();
        if (overlayBackgroundChanged(backgroundKey, nowKey)) {
            noah::settings::redrawingBackground = true;
            rc->m_frame++;
            if (noah::settings::redrawNotedBackground()) {
                captureOverlayBackground(bgTex);
            }
            noah::settings::redrawingBackground = false;
            backgroundKey = overlayBackgroundKey();
        }

        rc->Clear(1);
        if (rc->BeginScene()) {
            glDisable(GL_DEPTH_TEST);
            if (bgTex) {
                noah::gl::drawQuad(bgTex, 0.0f, 0.0f,
                                   static_cast<float>(rc->m_width),
                                   static_cast<float>(rc->m_height),
                                   0.0f, 1.0f, 1.0f, 0.0f,
                                   1.0f, 1.0f, 1.0f, 1.0f, false);
            }
            rc->Dim(0.45f);
            px = g_uiLeft + 90;
            py = g_uiTop + 56;
            if (GetResMgr()) {
                DrawDialogFrame(rc, px, py, pw / 20, ph / 20, 0, 0xFFFFFFFF, 1);
            }
            rc->EndScene();
        }
        if (rc->Lock()) {
            noah::settings::drawPanel2d(rc, state, px, py, pw, ph, true,
                                        noah::settings::PanelTheme::TitleDialog, true);
            rc->Unlock();
        }
        if (rc->BeginScene()) {
            noah::settings::drawPanel3d(rc, state, px, py, pw, ph, true,
                                        noah::settings::PanelTheme::TitleDialog, true);
            if (CResMgr* rm = GetResMgr()) {
                rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                            static_cast<CActRes*>(rm->Get("system\\cursors.act")),
                            static_cast<CSprRes*>(rm->Get("system\\cursors.spr")),
                            2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            }
            rc->EndScene();
        }
        rc->Present();
    }

    // Restore the frozen game frame so the outer Present() swaps back to the scene cleanly.
    if (bgTex) {
        rc->Clear(1);
        if (rc->BeginScene()) {
            glDisable(GL_DEPTH_TEST);
            noah::gl::drawQuad(bgTex, 0.0f, 0.0f,
                               static_cast<float>(rc->m_width),
                               static_cast<float>(rc->m_height),
                               0.0f, 1.0f, 1.0f, 0.0f,
                               1.0f, 1.0f, 1.0f, 1.0f, false);
            rc->EndScene();
        }
        glDeleteTextures(1, &bgTex);
    }

    noah::settings::setOverlayActive(false);
    ResetFrameTimer();
}

void CRC::Present() {
    if (!noah::settings::isOverlayActive() && !noah::dialogue::isHistoryActive() && noah::settings::consumeOverlayToggle()) {
        runSettingsOverlay(this);
    }
    if (!noah::settings::isOverlayActive() && !noah::dialogue::isHistoryActive() && noah::dialogue::consumeToggle()) {
        noah::dialogue::runHistory(this);
    }

    static uint64_t s_fpsWindowStart = 0;
    static int      s_fpsFrames      = 0;
    static int      s_fpsDisplay     = 0;

    uint64_t nowNs = SDL_GetTicksNS();
    if (s_fpsWindowStart == 0) {
        s_fpsWindowStart = nowNs;
    }
    ++s_fpsFrames;
    uint64_t elapsedNs = nowNs - s_fpsWindowStart;
    if (elapsedNs >= 250000000ULL) {
        s_fpsDisplay = static_cast<int>((static_cast<double>(s_fpsFrames) * 1e9 / static_cast<double>(elapsedNs)) + 0.5);
        s_fpsFrames = 0;
        s_fpsWindowStart = nowNs;
    }

    int w = 640, h = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &w, &h);
    }
    int vx = 0, vy = 0, vw = w, vh = h;
    noah::settings::computeViewport(w, h, vx, vy, vw, vh);

    if (noah::settings::current().showFps) {
        int lw = 640, lh = 480;
        noah::settings::computeLogicalResolution(vw, vh, lw, lh);
        glViewport(vx, vy, vw, vh);
        noah::gl::setScreenSize2D(static_cast<float>(lw), static_cast<float>(lh));
        glDisable(GL_DEPTH_TEST);
        char fpsBuf[32];
        std::snprintf(fpsBuf, sizeof(fpsBuf), "%d FPS", s_fpsDisplay);
        int textW = static_cast<int>(std::strlen(fpsBuf)) * 8;
        int fx = std::max(4, lw - textW - 10);
        int fy = lh - 22;
        DrawString(fx + 1, fy + 1, fpsBuf, 0, 0, 0, 0);
        DrawString(fx,     fy,     fpsBuf, 0, 255, 255, 255);
    }

    clearViewportMargins(w, h, vx, vy, vw, vh);
    m_frame++;
    g_facesDrawn = 0;
    if (!noah::settings::isOverlayActive()
        && noah::settings::backgroundScreen() == noah::settings::BackgroundScreen::Battle) {
        captureBattleFrame();
    }
    g_h.ShowFrame();
}

int  CRC::Lock()   { g_backBufferLocked = 1; return 1; }
void CRC::Unlock() { g_backBufferLocked = 0; }


void CRC::Dim(float amount) {
    float alpha = std::clamp(amount, 0.0f, 1.0f);
    noah::gl::drawQuad(0, 0.0f, 0.0f, static_cast<float>(m_width > 0 ? m_width : 640), static_cast<float>(m_height > 0 ? m_height : 480),
                       0.0f, 0.0f, 1.0f, 1.0f,
                       0.0f, 0.0f, 0.0f, alpha, false);
}

void CRC::FillRect(RECT* rect, DWORD color, DWORD colourBottom) {
    if (!rect) return;
    float r0, g0, b0, a0;
    float r1, g1, b1, a1;
    noah::gl::unpackARGB(color, r0, g0, b0, a0);
    noah::gl::unpackARGB(colourBottom, r1, g1, b1, a1);
    float x0 = static_cast<float>(rect->left);
    float y0 = static_cast<float>(rect->top);
    float x1 = static_cast<float>(rect->right);
    float y1 = static_cast<float>(rect->bottom);
    noah::gl::Vertex2D verts[6] = {
        {x0, y0, 0.0f, 0.0f, r0, g0, b0, a0},
        {x1, y0, 1.0f, 0.0f, r1, g1, b1, a1},
        {x1, y1, 1.0f, 1.0f, r1, g1, b1, a1},
        {x0, y0, 0.0f, 0.0f, r0, g0, b0, a0},
        {x1, y1, 1.0f, 1.0f, r1, g1, b1, a1},
        {x0, y1, 0.0f, 1.0f, r0, g0, b0, a0},
    };
    noah::gl::draw2DPrimitives(GL_TRIANGLES, 0, verts, 6, false, false);
}

void CRC::DrawFrame(RECT* rect, DWORD color) {
    if (!rect) return;
    float x0 = static_cast<float>(rect->left);
    float y0 = static_cast<float>(rect->top);
    float x1 = static_cast<float>(rect->right);
    float y1 = static_cast<float>(rect->bottom);
    noah::gl::drawLine2D(x0, y0, x1, y0, color);
    noah::gl::drawLine2D(x1, y0, x1, y1, color);
    noah::gl::drawLine2D(x1, y1, x0, y1, color);
    noah::gl::drawLine2D(x0, y1, x0, y0, color);
}

void CRC::DrawLine(int x1, int y1, int x2, int y2, DWORD color) {
    noah::gl::drawLine2D(static_cast<float>(x1), static_cast<float>(y1),
                         static_cast<float>(x2), static_cast<float>(y2), color);
}

void CRC::FillTriangle(CScreenVertex* verts) {
    if (!verts) return;
    noah::gl::drawTriangle2D(verts);
}

void CRC::DrawPicture(CTexture* tex, int part) {
    if (!tex) return;
    GLuint glTex = ptrToGL(tex->GetTexture());
    if (!glTex) return;
    if (part < 0 || part > 4) part = 0;
    float x0 = 0.0f, y0 = 0.0f, x1 = static_cast<float>(m_width), y1 = static_cast<float>(m_height);
    float hw = static_cast<float>(m_halfWidth);
    float hh = static_cast<float>(m_halfHeight);
    switch (part) {
        case 0: x0 = 0.0f; y0 = 0.0f; x1 = hw;   y1 = hh;   break;
        case 1: x0 = hw;   y0 = 0.0f; x1 = static_cast<float>(m_width);  y1 = hh;   break;
        case 2: x0 = 0.0f; y0 = hh;   x1 = hw;   y1 = static_cast<float>(m_height); break;
        case 3: x0 = hw;   y0 = hh;   x1 = static_cast<float>(m_width);  y1 = static_cast<float>(m_height); break;
        case 4: default: break;
    }
    noah::gl::drawQuad(glTex, x0, y0, x1, y1,
                       0.0f, 0.0f, 1.0f, 1.0f,
                       1.0f, 1.0f, 1.0f, 1.0f, false);
}

void CRC::DrawTexture(RECT* rect, CTexture* tex, float alpha, DWORD rgb, int u, int v) {
    if (!rect || !tex) return;
    GLuint glTex = ptrToGL(tex->GetTexture());
    if (!glTex) return;
    float r = static_cast<float>((rgb >> 16) & 0xFF) / 255.0f;
    float g = static_cast<float>((rgb >> 8) & 0xFF) / 255.0f;
    float b = static_cast<float>(rgb & 0xFF) / 255.0f;
    float a = alpha;
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    float uRep = (u > 0) ? static_cast<float>(u) : 1.0f;
    float vRep = (v > 0) ? static_cast<float>(v) : 1.0f;
    noah::gl::drawQuad(glTex,
                       static_cast<float>(rect->left), static_cast<float>(rect->top),
                       static_cast<float>(rect->right), static_cast<float>(rect->bottom),
                       0.0f, vRep, uRep, 0.0f,
                       r, g, b, a, false);
}

void CRC::DrawSpr(int x, int y, CSprRes* spr, int frameIdx, DWORD color) {
    if (!spr) return;
    if (frameIdx < 0) return;
    GLuint glTex = 0;
    int w = 0, h = 0;
    if (frameIdx < static_cast<int>(spr->m_frames.size()) && spr->m_frames[frameIdx]) {
        CSprFrame* f = spr->m_frames[frameIdx];
        glTex = ptrToGL(f->m_decal.m_texture);
        w = f->GetWidth();
        h = f->GetHeight();
    }
    if (!glTex || w <= 0 || h <= 0) return;
    float r, g, b, a;
    noah::gl::unpackARGB(color, r, g, b, a);
    noah::gl::drawQuad(glTex,
                       static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(x + w), static_cast<float>(y + h),
                       0.0f, 0.0f, 1.0f, 1.0f,
                       r, g, b, a, false);
}

static void drawActImpl(int x, int y, CActRes* act, CSprRes* spr, int action, int motion,
                        float scale, int angle, DWORD color, bool widePalette) {
    if (!act || !spr || !act->m_actions) return;
    if (action < 0 || action >= act->m_actionCount) return;
    CActAction* aRec = act->m_actions[action];
    if (!aRec || !aRec->m_frames) return;
    if (motion < 0 || motion >= aRec->m_frameCount) return;
    CActFrame* fRec = aRec->m_frames[motion];
    if (!fRec || !fRec->m_layers) return;

    float cr, cg, cb, ca;
    noah::gl::unpackARGB(color, cr, cg, cb, ca);
    float sc = (scale != 0.0f) ? scale : 1.0f;

    for (int i = 0; i < fRec->m_layerCount; ++i) {
        CActLayer* layer = fRec->m_layers[i];
        if (!layer || layer->index < 0) continue;

        GLuint glTex = 0;
        int w = 0, h = 0;
        if (layer->type == 0) {
            if (layer->index < static_cast<int>(spr->m_frames.size()) && spr->m_frames[layer->index]) {
                CSprFrame* f = spr->m_frames[layer->index];
                glTex = ptrToGL(f->m_decal.m_texture);
                w = f->GetWidth();
                h = f->GetHeight();
            }
        } else {
            if (layer->index < static_cast<int>(spr->m_rgbaFrames.size()) && spr->m_rgbaFrames[layer->index]) {
                CSprRgbaFrame* f = spr->m_rgbaFrames[layer->index];
                glTex = ptrToGL(f->m_texture.GetTexture());
                w = static_cast<int>(f->m_texture.m_width);
                h = static_cast<int>(f->m_texture.m_height);
            }
        }
        if (!glTex || w <= 0 || h <= 0) continue;

        float lsc = (layer->scale != 0.0f ? layer->scale : 1.0f) * sc;
        float lr = cr * (static_cast<float>(layer->r) / 255.0f);
        float lg = cg * (static_cast<float>(layer->g) / 255.0f);
        float lb = cb * (static_cast<float>(layer->b) / 255.0f);
        float la = ca * (static_cast<float>(layer->a) / 255.0f);

        if (angle != 0) {
            const float rad = static_cast<float>(angle) * (3.14159265358979323846f / 180.0f);
            const float c = std::cos(rad);
            const float s = std::sin(rad);
            const float lx0 = static_cast<float>(layer->x) * lsc;
            const float ly0 = static_cast<float>(layer->y) * lsc;
            const float lx1 = static_cast<float>(layer->x + w - 1) * lsc;
            const float ly1 = static_cast<float>(layer->y + h - 1) * lsc;
            noah::gl::drawQuad4(glTex,
                                static_cast<float>(x) + (lx0 * c - ly0 * s),
                                static_cast<float>(y) + (lx0 * s + ly0 * c),
                                static_cast<float>(x) + (lx1 * c - ly0 * s),
                                static_cast<float>(y) + (lx1 * s + ly0 * c),
                                static_cast<float>(x) + (lx1 * c - ly1 * s),
                                static_cast<float>(y) + (lx1 * s + ly1 * c),
                                static_cast<float>(x) + (lx0 * c - ly1 * s),
                                static_cast<float>(y) + (lx0 * s + ly1 * c),
                                0.0f, 0.0f, 1.0f, 1.0f,
                                lr, lg, lb, la, false);
        } else {
            float x0 = static_cast<float>(x) + static_cast<float>(layer->x) * lsc;
            float y0 = static_cast<float>(y) + static_cast<float>(layer->y) * lsc;
            float x1 = x0 + static_cast<float>(w) * lsc + ((widePalette && layer->type == 0) ? 64.0f : 0.0f);
            float y1 = y0 + static_cast<float>(h) * lsc;
            float u0 = (layer->flags & 1) ? 1.0f : 0.0f;
            float u1 = (layer->flags & 1) ? 0.0f : 1.0f;
            noah::gl::drawQuad(glTex, x0, y0, x1, y1, u0, 0.0f, u1, 1.0f,
                               lr, lg, lb, la, false);
        }
    }
}

void CRC::DrawAct(int x, int y, CActRes* act, CSprRes* spr, int action, int motion,
                  float scale, int angle, DWORD color, int /*zWrite*/) {
    if (PadCursorHidden() && act && x == g_mouse.GetX() && y == g_mouse.GetY()) {
        std::string name = GetResMgr() ? GetResMgr()->FindName(act) : std::string();
        if (name.find("cursors.act") != std::string::npos)
            return;
    }
    drawActImpl(x, y, act, spr, action, motion, scale, angle, color, false);
}

void CRC::DrawAct2(int x, int y, CActRes* act, CSprRes* spr, int action, int motion,
                   float scale, int angle, DWORD color, int /*zWrite*/) {
    drawActImpl(x, y, act, spr, action, motion, scale, angle, color, true);
}

static void drawGlyphFrom(const BYTE* glyphs, size_t bytes, int glyph, int width,
                          uint32_t key, int x, int y, int r, int g, int b, int clip, int screenH);

static void drawStringImpl(CRC* rc, int x, int y, const char* text, int clip,
                           int r, int g, int b, bool invert) {
    if (!text) return;
    while (*text) {
        BYTE c = static_cast<BYTE>(*text++);
        if (c & 0x80) {
            BYTE trail = static_cast<BYTE>(*text);
            if (!trail) break;
            text++;
            int dr = invert ? (255 - r) : r;
            int dg = invert ? (255 - g) : g;
            int db = invert ? (255 - b) : b;
            if (noah::editionKorean()) {
                int screenH = rc->m_height;
                if (c > 0xCA) {
                    int glyph = (c - 0xCA) * 0x5E + trail - 0xA1;
                    if (glyph < 0x1318)
                        drawGlyphFrom(g_glyphsHanja, sizeof(g_glyphsHanja), glyph, 18,
                                      0x10000000u | static_cast<uint32_t>(glyph),
                                      x, y, dr, dg, db, clip, screenH);
                } else if (c == 0xA4) {
                    int glyph = trail - 0xA1;
                    if (glyph >= 0)
                        drawGlyphFrom(g_glyphsJamo, sizeof(g_glyphsJamo), glyph, 18,
                                      0x20000000u | static_cast<uint32_t>(glyph),
                                      x, y, dr, dg, db, clip, screenH);
                } else {
                    int glyph = (c - 0xB0) * 0x5E + trail - 0xA1;
                    if (glyph >= 0 && glyph < 0x92E)
                        drawGlyphFrom(g_glyphsArcfont, sizeof(g_glyphsArcfont), glyph, 18,
                                      0x40000000u | static_cast<uint32_t>(glyph),
                                      x, y, dr, dg, db, clip, screenH);
                }
                x += 17;
            } else {
                if (c >= 0x81) {
                    int glyph = noah::editionChina()
                        ? (c - 0x81) * 0xBF + trail - 0x40
                        : SjisGlyph(c, trail);
                    rc->DrawGlyph2(x, y, glyph, dr, dg, db, clip);
                }
                x += noah::editionChina() ? 17 : 15;
            }
        } else if (c == '&') {
            if (!*text) break;
            switch (*text++) {
                case 'r': r = 255;  g = 0;    b = 0;    break;
                case 'g': r = 0;    g = 255;  b = 0;    break;
                case 'b': r = 0;    g = 0;    b = 255;  break;
                case 'y': r = 255;  g = 255;  b = 0;    break;
                case 's': r = 0;    g = 255;  b = 255;  break;
                case 'm': r = 255;  g = 0;    b = 255;  break;
                case 'e': r = 0x88; g = 0x88; b = 0x88; break;
                case 'w': r = 255;  g = 255;  b = 255;  break;
            }
        } else if (c == '<') {
            if (*text == '%') {
                r = 255; g = 255; b = 0;
                text++;
            }
        } else if (c == '%') {
            if (*text == '>') {
                r = 255; g = 255; b = 255;
                text++;
            }
        } else {
            if (c != '_') {
                int dr = invert ? (255 - r) : r;
                int dg = invert ? (255 - g) : g;
                int db = invert ? (255 - b) : b;
                if (invert)
                    rc->DrawGlyph1Inv(x, y, c, dr, dg, db, clip);
                else
                    rc->DrawGlyph1(x, y, c, dr, dg, db, clip);
            }
            x += g_charWidths[c];
        }
    }
}

void CRC::DrawString(int x, int y, const char* text, int clip, int r, int g, int b) {
    drawStringImpl(this, x, y, text, clip, r, g, b, false);
}

void CRC::DrawStringInv(int x, int y, const char* text, int clip, int r, int g, int b) {
    drawStringImpl(this, x, y, text, clip, r, g, b, true);
}

void CRC::DrawStringRight(int x, int y, const char* text, int clip, int r, int g, int b) {
    int w = GetStringWidth(text);
    DrawStringInv(x - w, y, text, clip, r, g, b);
}

void CRC::DrawStringRight0(int x, int y, const char* text, int clip, int r, int g, int b) {
    int w = GetStringWidth(text);
    DrawString(x - w, y, text, clip, r, g, b);
}

void CRC::DrawMovie(RECT* rc, IDirect3DTexture2* left, IDirect3DTexture2* right, float alpha, DWORD rgb) {
    if (!rc) return;
    GLuint leftTex = static_cast<GLuint>(reinterpret_cast<uintptr_t>(left));
    GLuint rightTex = static_cast<GLuint>(reinterpret_cast<uintptr_t>(right));
    if (!leftTex) return;

    float r = static_cast<float>((rgb >> 16) & 0xFF) / 255.0f;
    float g = static_cast<float>((rgb >> 8) & 0xFF) / 255.0f;
    float b = static_cast<float>(rgb & 0xFF) / 255.0f;
    float a = std::clamp(alpha, 0.0f, 1.0f);
    bool blend = (a < 0.999f);

    if (!rightTex) {
        noah::gl::drawQuad(leftTex,
                           static_cast<float>(rc->left), static_cast<float>(rc->top),
                           static_cast<float>(rc->right), static_cast<float>(rc->bottom),
                           0.0f, 0.0f, 1.0f, 1.0f,
                           r, g, b, a, blend);
    } else {
        float midX = static_cast<float>((rc->left + rc->right) / 2);
        noah::gl::drawQuad(leftTex,
                           static_cast<float>(rc->left), static_cast<float>(rc->top),
                           midX, static_cast<float>(rc->bottom),
                           0.0f, 0.9375f, 0.625f, 0.0f,
                           r, g, b, a, blend);
        noah::gl::drawQuad(rightTex,
                           midX, static_cast<float>(rc->top),
                           static_cast<float>(rc->right), static_cast<float>(rc->bottom),
                           0.0f, 0.9375f, 0.625f, 0.0f,
                           r, g, b, a, blend);
    }
}
static GLuint s_savedRectTex[4] = {0, 0, 0, 0};
static int s_savedRectW[4]      = {0, 0, 0, 0};
static int s_savedRectH[4]      = {0, 0, 0, 0};
static int s_savedScreenW[4]    = {0, 0, 0, 0};
static int s_savedScreenH[4]    = {0, 0, 0, 0};

static void freeSavedRectTextures() {
    for (int i = 0; i < 4; ++i) {
        if (s_savedRectTex[i]) {
            if (glIsTexture(s_savedRectTex[i])) glDeleteTextures(1, &s_savedRectTex[i]);
            s_savedRectTex[i] = 0;
        }
        s_savedRectW[i] = s_savedRectH[i] = 0;
        s_savedScreenW[i] = s_savedScreenH[i] = 0;
    }
}


int CRC::DrawStoredBattleFrame() {
    if (!s_battleFrameValid || !s_battleFrameTex || !glIsTexture(s_battleFrameTex)) {
        return 0;
    }
    Clear(1);
    if (BeginScene()) {
        glDisable(GL_DEPTH_TEST);
        noah::gl::drawQuad(s_battleFrameTex, 0.0f, 0.0f,
                           static_cast<float>(m_width), static_cast<float>(m_height),
                           0.0f, 1.0f, 1.0f, 0.0f,
                           1.0f, 1.0f, 1.0f, 1.0f, false);
        EndScene();
    }
    return 1;
}

int CRC::SaveRect(int slot, int left, int top, int right, int bottom) {
    if (slot < 0 || slot >= 4) return 0;
    s_savedRectW[slot] = right - left;
    s_savedRectH[slot] = bottom - top;
    s_savedScreenW[slot] = m_width;
    s_savedScreenH[slot] = m_height;
    if (right <= left || bottom <= top) return 1;

    int lw = m_width > 0 ? m_width : 640;
    int lh = m_height > 0 ? m_height : 480;
    int fbW = lw, fbH = lh;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    if (fbW <= 0 || fbH <= 0) return 0;

    int vx = 0, vy = 0, vw = fbW, vh = fbH;
    noah::settings::computeViewport(fbW, fbH, vx, vy, vw, vh);

    int px0 = vx + std::clamp(left * vw / lw, 0, vw);
    int px1 = vx + std::clamp(right * vw / lw, 0, vw);
    int pyTop = std::clamp(top * vh / lh, 0, vh);
    int pyBot = std::clamp(bottom * vh / lh, 0, vh);
    int pw = px1 - px0;
    int ph = pyBot - pyTop;
    if (pw <= 0 || ph <= 0) return 1;

    glActiveTexture(GL_TEXTURE0);
    if (!s_savedRectTex[slot] || !glIsTexture(s_savedRectTex[slot])) {
        s_savedRectTex[slot] = 0;
        glGenTextures(1, &s_savedRectTex[slot]);
    }
    glBindTexture(GL_TEXTURE_2D, s_savedRectTex[slot]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glReadBuffer(GL_BACK);
    // GL_RGB: the default framebuffer has no alpha, and OpenGL ES rejects
    // copying more components than the source has.
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, px0, vy + (vh - pyBot), pw, ph, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    return 1;
}

int CRC::RestoreRect(int slot, int left, int top, int right, int bottom) {
    if (slot < 0 || slot >= 4) return 0;
    if (right <= left || bottom <= top) return 1;
    // If resolution, UI scale, aspect ratio, or fullscreen changed while the Diary
    // was open, the saved border strip no longer matches the new geometry. Fill with
    // a clean dark backdrop instead of stretching stale pixels.
    if (!s_savedRectTex[slot] || !glIsTexture(s_savedRectTex[slot]) ||
        s_savedRectW[slot] != (right - left) || s_savedRectH[slot] != (bottom - top) ||
        s_savedScreenW[slot] != m_width || s_savedScreenH[slot] != m_height) {
        noah::gl::drawQuad(0,
                           static_cast<float>(left), static_cast<float>(top),
                           static_cast<float>(right), static_cast<float>(bottom),
                           0.0f, 0.0f, 1.0f, 1.0f,
                           0.0f, 0.0f, 0.0f, 1.0f, false);
        return 1;
    }

    // glReadPixels stored rows bottom-to-top, so flip V (1 -> 0) when blitting back.
    noah::gl::drawQuad(s_savedRectTex[slot],
                       static_cast<float>(left), static_cast<float>(top),
                       static_cast<float>(right), static_cast<float>(bottom),
                       0.0f, 1.0f, 1.0f, 0.0f,
                       1.0f, 1.0f, 1.0f, 1.0f, false);
    return 1;
}
static constexpr int kThumbW = 220;
static constexpr int kThumbH = 180;
static std::vector<uint8_t> s_thumbBgr; // bottom-up 220x180 24-bit BGR (.srs format)
static GLuint s_thumbTex = 0;
static std::string s_thumbCachedPath;

static void uploadThumbFromBgr(const uint8_t* bgr) {
    std::vector<uint8_t> rgba(static_cast<size_t>(kThumbW) * kThumbH * 4);
    for (int row = 0; row < kThumbH; ++row) {
        const uint8_t* srcRow = bgr + static_cast<size_t>(kThumbH - 1 - row) * kThumbW * 3;
        uint8_t* dstRow = rgba.data() + static_cast<size_t>(row) * kThumbW * 4;
        for (int x = 0; x < kThumbW; ++x) {
            dstRow[x * 4 + 0] = srcRow[x * 3 + 2]; // R
            dstRow[x * 4 + 1] = srcRow[x * 3 + 1]; // G
            dstRow[x * 4 + 2] = srcRow[x * 3 + 0]; // B
            dstRow[x * 4 + 3] = 255;
        }
    }
    glActiveTexture(GL_TEXTURE0);
    if (!s_thumbTex || !glIsTexture(s_thumbTex)) {
        s_thumbTex = 0;
        glGenTextures(1, &s_thumbTex);
    }
    glBindTexture(GL_TEXTURE_2D, s_thumbTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kThumbW, kThumbH, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

static int saveThumbnailCommon(const char* path) {
    if (!path || s_thumbBgr.size() != static_cast<size_t>(kThumbW) * kThumbH * 3) return 0;
    FILE* fp = fopen(path, "wb");
    if (!fp) return 0;
    fwrite(s_thumbBgr.data(), 1, s_thumbBgr.size(), fp);
    fclose(fp);
    s_thumbCachedPath.clear();
    return 1;
}

static void drawThumbnailCommon(int x, int y, const char* path) {
    if (!path) {
        if (s_thumbBgr.size() != static_cast<size_t>(kThumbW) * kThumbH * 3) return;
        if (s_thumbCachedPath != "__mem__" || !s_thumbTex) {
            uploadThumbFromBgr(s_thumbBgr.data());
            s_thumbCachedPath = "__mem__";
        }
    } else {
        if (s_thumbCachedPath != path || !s_thumbTex) {
            FILE* fp = fopen(path, "rb");
            if (!fp) return;
            std::vector<uint8_t> bgr(static_cast<size_t>(kThumbW) * kThumbH * 3);
            size_t got = fread(bgr.data(), 1, bgr.size(), fp);
            fclose(fp);
            if (got != bgr.size()) return;
            uploadThumbFromBgr(bgr.data());
            s_thumbCachedPath = path;
        }
    }
    if (!s_thumbTex) return;
    noah::gl::drawQuad(s_thumbTex,
                       static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(x + kThumbW), static_cast<float>(y + kThumbH),
                       0.0f, 0.0f, 1.0f, 1.0f,
                       1.0f, 1.0f, 1.0f, 1.0f, false);
}

HRESULT CRC::MakeThumbnail() {
    int fbW = 640, fbH = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    if (fbW <= 0 || fbH <= 0) return 0;
    // RGBA is the only format OpenGL ES guarantees for glReadPixels.
    std::vector<uint8_t> fb(static_cast<size_t>(fbW) * fbH * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, fb.data());
    // glReadPixels is already bottom-up; downsample to 220x180 bottom-up BGR
    s_thumbBgr.resize(static_cast<size_t>(kThumbW) * kThumbH * 3);
    for (int y = 0; y < kThumbH; ++y) {
        int sy = y * fbH / kThumbH;
        const uint8_t* srcRow = fb.data() + static_cast<size_t>(sy) * fbW * 4;
        uint8_t* dstRow = s_thumbBgr.data() + static_cast<size_t>(y) * kThumbW * 3;
        for (int x = 0; x < kThumbW; ++x) {
            int sx = x * fbW / kThumbW;
            dstRow[x * 3 + 0] = srcRow[sx * 4 + 2]; // B
            dstRow[x * 3 + 1] = srcRow[sx * 4 + 1]; // G
            dstRow[x * 3 + 2] = srcRow[sx * 4 + 0]; // R
        }
    }
    s_thumbCachedPath.clear();
    return 1;
}

// 3D scene bucket flushes implemented in render3d_gl.cpp

// --- CRC565 / CRC555 concrete virtuals ---
static std::unordered_map<const CBitmapRes*, GLuint> s_bitmapCache;

void ReleaseBitmapTexture(const CBitmapRes* bmp) {
    auto it = s_bitmapCache.find(bmp);
    if (it == s_bitmapCache.end()) return;
    if (SDL_GL_GetCurrentContext())
        noah::gl::deleteTexture(it->second);
    s_bitmapCache.erase(it);
}

static GLuint cachedBitmapTexture(CBitmapRes* bmp) {
    auto it = s_bitmapCache.find(bmp);
    if (it != s_bitmapCache.end()) return it->second;

    int w = bmp->m_width;
    int h = bmp->m_height;
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4, 0);
    uint8_t* out = rgba.data();
    for (int row = 0; row < h && row < static_cast<int>(bmp->m_rows.size()); ++row) {
        const BYTE* p = bmp->m_rows[row];
        if (!p) continue;
        int cx = 0;
        while (cx < w) {
            BYTE op = p[0];
            WORD count = static_cast<WORD>(p[1] | (p[2] << 8));
            p += 3;
            if (op == 0) {
                cx += count;
            } else if (op == 1) {
                for (int i = 0; i < count && cx < w; ++i, ++cx) {
                    uint8_t pa = p[0], pb = p[1], pg = p[2], pr = p[3];
                    p += 4;
                    size_t dst = (static_cast<size_t>(row) * w + cx) * 4;
                    out[dst + 0] = pr;
                    out[dst + 1] = pg;
                    out[dst + 2] = pb;
                    out[dst + 3] = pa;
                }
            } else if (op == 2) {
                for (int i = 0; i < count && cx < w; ++i, ++cx) {
                    WORD px = static_cast<WORD>(p[0] | (p[1] << 8));
                    p += 2;
                    size_t dst = (static_cast<size_t>(row) * w + cx) * 4;
                    out[dst + 0] = static_cast<uint8_t>(((px >> 11) & 0x1F) * 255 / 31);
                    out[dst + 1] = static_cast<uint8_t>(((px >> 5) & 0x3F) * 255 / 63);
                    out[dst + 2] = static_cast<uint8_t>((px & 0x1F) * 255 / 31);
                    out[dst + 3] = 255;
                }
            } else if (op == 3) {
                for (int i = 0; i < count && cx < w; ++i, ++cx) {
                    uint8_t pa = *p++;
                    size_t dst = (static_cast<size_t>(row) * w + cx) * 4;
                    out[dst + 0] = 255;
                    out[dst + 1] = 255;
                    out[dst + 2] = 255;
                    out[dst + 3] = pa;
                }
            } else {
                break;
            }
        }
    }
    GLuint tex = noah::gl::uploadRGBA(out, w, h, false);
    if (tex) s_bitmapCache.emplace(bmp, tex);
    return tex;
}

static void drawBitmapCommon(int x, int y, CBitmapRes* bmp, int /*scale*/, float r, float g, float b, float a) {
    if (!bmp || bmp->m_width <= 0 || bmp->m_height <= 0) return;
    GLuint tex = cachedBitmapTexture(bmp);
    if (!tex) return;
    int w = bmp->m_width;
    int h = bmp->m_height;
    noah::gl::drawQuad(tex, static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(x + w), static_cast<float>(y + h),
                       0.0f, 0.0f, 1.0f, 1.0f, r, g, b, a, false);
}

static void drawGlyphFrom(const BYTE* glyphs, size_t bytes, int glyph, int width,
                          uint32_t key, int x, int y, int r, int g, int b, int clip, int screenH) {
    if (glyph < 0) return;
    size_t base = static_cast<size_t>(glyph) * 0x144;
    if (base + static_cast<size_t>(width) * 18 > bytes) return;
    uint8_t alpha[18 * 18];
    const uint8_t* src = nullptr;
    if (!noah::gl::glyphTextureCached(key)) {
        for (int yy = 0; yy < 18; ++yy) {
            for (int cx = 0; cx < width; ++cx) {
                alpha[yy * width + cx] = glyphs[base + cx * 0x12 + yy];
            }
        }
        src = alpha;
    }
    noah::gl::drawGlyphBitmap(key, x, y, width, 18, src, r, g, b, clip, screenH);
}

static void drawGlyph2Common(int x, int y, int glyph, int r, int g, int b, int clip, int screenH) {
    int width = noah::editionChina() ? 18 : 16;
    drawGlyphFrom(g_glyphs2, sizeof(g_glyphs2), glyph, width,
                  0x80000000u | static_cast<uint32_t>(glyph), x, y, r, g, b, clip, screenH);
}

static void drawGlyph1Common(int x, int y, int ch, int r, int g, int b, int clip, int screenH) {
    int c = ch & 0x7F;
    int adv = g_charWidths[c];
    if (adv <= 0 || adv > 15) return;
    size_t base = static_cast<size_t>(c) * 0x10E;
    if (base + static_cast<size_t>(adv) * 18 > sizeof(g_glyphs1)) return;
    uint32_t key = static_cast<uint32_t>(c) | (static_cast<uint32_t>(adv) << 8);
    uint8_t alpha[15 * 18];
    const uint8_t* src = nullptr;
    if (!noah::gl::glyphTextureCached(key)) {
        for (int yy = 0; yy < 18; ++yy) {
            for (int cx = 0; cx < adv; ++cx) {
                alpha[static_cast<size_t>(yy) * adv + cx] = g_glyphs1[base + cx * 0x12 + yy];
            }
        }
        src = alpha;
    }
    noah::gl::drawGlyphBitmap(key, x, y, adv, 18, src, r, g, b, clip, screenH);
}

static int saveScreenshotCommon(const char* path) {
    if (!path || !*path) return 0;

    int fbW = 640, fbH = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    if (fbW <= 0 || fbH <= 0) return 0;

    std::vector<uint8_t> rgba(static_cast<size_t>(fbW) * fbH * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, fbW, fbH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

    const int rowStride = (fbW * 3 + 3) & ~3;
    const uint32_t imageSize = static_cast<uint32_t>(rowStride * fbH);
    const uint32_t fileSize = 54u + imageSize;

    uint8_t header[54] = {};
    header[0] = 'B'; header[1] = 'M';
    header[2] = static_cast<uint8_t>(fileSize & 0xFF);
    header[3] = static_cast<uint8_t>((fileSize >> 8) & 0xFF);
    header[4] = static_cast<uint8_t>((fileSize >> 16) & 0xFF);
    header[5] = static_cast<uint8_t>((fileSize >> 24) & 0xFF);
    header[10] = 54;
    header[14] = 40;
    header[18] = static_cast<uint8_t>(fbW & 0xFF);
    header[19] = static_cast<uint8_t>((fbW >> 8) & 0xFF);
    header[20] = static_cast<uint8_t>((fbW >> 16) & 0xFF);
    header[21] = static_cast<uint8_t>((fbW >> 24) & 0xFF);
    header[22] = static_cast<uint8_t>(fbH & 0xFF);
    header[23] = static_cast<uint8_t>((fbH >> 8) & 0xFF);
    header[24] = static_cast<uint8_t>((fbH >> 16) & 0xFF);
    header[25] = static_cast<uint8_t>((fbH >> 24) & 0xFF);
    header[26] = 1;
    header[28] = 24;
    header[34] = static_cast<uint8_t>(imageSize & 0xFF);
    header[35] = static_cast<uint8_t>((imageSize >> 8) & 0xFF);
    header[36] = static_cast<uint8_t>((imageSize >> 16) & 0xFF);
    header[37] = static_cast<uint8_t>((imageSize >> 24) & 0xFF);

    FILE* fp = fopen(path, "wb");
    if (!fp) {
        std::fprintf(stderr, "[NOAH] Failed to write screenshot '%s'\n", path);
        return 0;
    }

    std::fwrite(header, 1, sizeof(header), fp);
    std::vector<uint8_t> row(static_cast<size_t>(rowStride), 0);
    // OpenGL glReadPixels is already bottom-up, matching positive-height BMP rows.
    for (int y = 0; y < fbH; ++y) {
        const uint8_t* src = rgba.data() + static_cast<size_t>(y) * fbW * 4;
        for (int x = 0; x < fbW; ++x) {
            row[static_cast<size_t>(x) * 3 + 0] = src[static_cast<size_t>(x) * 4 + 2]; // B
            row[static_cast<size_t>(x) * 3 + 1] = src[static_cast<size_t>(x) * 4 + 1]; // G
            row[static_cast<size_t>(x) * 3 + 2] = src[static_cast<size_t>(x) * 4 + 0]; // R
        }
        std::fwrite(row.data(), 1, row.size(), fp);
    }
    std::fclose(fp);
    std::fprintf(stderr, "[NOAH] Saved screenshot: %s (%dx%d)\n", path, fbW, fbH);
    return 1;
}

int  CRC565::SaveScreenshot(const char* path) { return saveScreenshotCommon(path); }
void CRC565::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale) {
    drawBitmapCommon(x, y, bmp, scale, 1.0f, 1.0f, 1.0f, 1.0f);
}
void CRC565::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale) {
    float r, g, b, a;
    noah::gl::unpackARGB(rgb, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    drawBitmapCommon(x, y, bmp, scale, r, g, b, a);
}
int  CRC565::SaveThumbnail(const char* path) { return saveThumbnailCommon(path); }
void CRC565::DrawThumbnail(int x, int y, const char* path) { drawThumbnailCommon(x, y, path); }
void CRC565::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip) {
    drawGlyph2Common(x, y, glyph, r, g, b, clip, m_height);
}
void CRC565::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}
void CRC565::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}

int  CRC555::SaveScreenshot(const char* path) { return saveScreenshotCommon(path); }
void CRC555::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale) {
    drawBitmapCommon(x, y, bmp, scale, 1.0f, 1.0f, 1.0f, 1.0f);
}
void CRC555::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale) {
    float r, g, b, a;
    noah::gl::unpackARGB(rgb, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    drawBitmapCommon(x, y, bmp, scale, r, g, b, a);
}
int  CRC555::SaveThumbnail(const char* path) { return saveThumbnailCommon(path); }
void CRC555::DrawThumbnail(int x, int y, const char* path) { drawThumbnailCommon(x, y, path); }
void CRC555::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip) {
    drawGlyph2Common(x, y, glyph, r, g, b, clip, m_height);
}
void CRC555::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}
void CRC555::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}

CRC::CRC()
{
    // Each screen creates its renderer again. The original constructor
    // clears fog here, so fog from the previous map does not carry over.
    m_frame = 0;
    g_fogMode = 3;
    g_fogColor = 0xFFFFFFFF;
    g_fogStart = 0;
    g_fogEnd = 1.0f;
    g_fogDensity = 0.33f;
    m_fogDirty = 1;
    g_fogEnabled = 0;
    m_fogDirty = 0;
    m_38 = 0;
    ResetClip();
}
CRC::~CRC() { FreeBuckets(); freeSavedRectTextures(); }

void CRC::DrawSprQuad(int x0, int y0, int x1, int y1, int x2, int y2,
                      int x3, int y3, CSprFrame* frame, DWORD argb, int /*zWrite*/) {
    if (!frame) return;
    GLuint glTex = ptrToGL(frame->m_decal.m_texture);
    if (!glTex || frame->GetWidth() <= 0 || frame->GetHeight() <= 0) return;

    float cr, cg, cb, ca;
    noah::gl::unpackARGB(argb, cr, cg, cb, ca);
    noah::gl::drawQuad4(glTex,
                        static_cast<float>(x0), static_cast<float>(y0),
                        static_cast<float>(x1), static_cast<float>(y1),
                        static_cast<float>(x2), static_cast<float>(y2),
                        static_cast<float>(x3), static_cast<float>(y3),
                        0.0f, 0.0f, 1.0f, 1.0f,
                        cr, cg, cb, ca, false);
}

void CRC::DrawSprFrame(int x, int y, CSprFrame* frame, float scale, int angle,
                       DWORD color, int /*zWrite*/) {
    if (!frame) return;
    GLuint glTex = ptrToGL(frame->m_decal.m_texture);
    int w = frame->GetWidth();
    int h = frame->GetHeight();
    if (!glTex || w <= 0 || h <= 0) return;

    float sc = (scale != 0.0f) ? scale : 1.0f;
    if (angle != 0) {
        const float rad = static_cast<float>(angle) * (3.14159265358979323846f / 180.0f);
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        const int x0 = static_cast<int>(-w / 2 * sc);
        const int y0 = static_cast<int>(-h / 2 * sc);
        const int x1 = static_cast<int>(w / 2 * sc);
        const int y1 = static_cast<int>(h / 2 * sc);
        DrawSprQuad(static_cast<int>(x + (x0 * c - y0 * s)), static_cast<int>(y + (x0 * s + y0 * c)),
                    static_cast<int>(x + (x1 * c - y0 * s)), static_cast<int>(y + (x1 * s + y0 * c)),
                    static_cast<int>(x + (x1 * c - y1 * s)), static_cast<int>(y + (x1 * s + y1 * c)),
                    static_cast<int>(x + (x0 * c - y1 * s)), static_cast<int>(y + (x0 * s + y1 * c)),
                    frame, color, 1);
        return;
    }

    float cr, cg, cb, ca;
    noah::gl::unpackARGB(color, cr, cg, cb, ca);
    noah::gl::drawQuad(glTex,
                       static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(x) + static_cast<float>(w) * sc,
                       static_cast<float>(y) + static_cast<float>(h) * sc,
                       0.0f, 0.0f, 1.0f, 1.0f,
                       cr, cg, cb, ca, false);
}

int g_i = 0;
int g_k = 0;
void CRC::ResetClip() {}

void CRC::SetSize(int w, int h) {
    const float kFovX = 15.0f;
    const float kFovY = 15.0f;
    const float kDeg2Rad = 3.14159265358979323846f / 180.0f;
    m_width = w;
    m_height = h;
    m_halfWidth = w / 2;
    m_halfHeight = h / 2;
    m_aspect = static_cast<float>(h) / static_cast<float>(w);
    m_projScaleX = static_cast<float>(m_halfWidth) / std::tan((kFovX * 0.5f) * kDeg2Rad);
    m_proj08 = static_cast<float>(m_halfHeight) / std::tan((kFovY * 0.5f) * kDeg2Rad);
    m_projX = std::tan((90.0f - kFovX * 0.5f) * kDeg2Rad);
    m_projY = std::tan((90.0f - kFovY * 0.5f) * kDeg2Rad);
    m_projScaleX *= m_aspect;
    m_projX *= m_aspect;
    m_centerX = w / 2;
    m_centerY = static_cast<int>(h / 2 - static_cast<float>(h) / 480.0f * 35.0f);
    ResetClip();
}

void CaptureControlsBackground() {
    captureOverlayBackground(s_controlsBg);
}

void DrawControlsBackground(CRC* rc) {
    if (!s_controlsBg || !rc) return;
    noah::gl::drawQuad(s_controlsBg, 0.0f, 0.0f,
                       static_cast<float>(rc->m_width),
                       static_cast<float>(rc->m_height),
                       0.0f, 1.0f, 1.0f, 0.0f,
                       1.0f, 1.0f, 1.0f, 1.0f, false);
}
