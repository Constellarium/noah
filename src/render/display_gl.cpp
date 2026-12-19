#define GL_GLEXT_PROTOTYPES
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
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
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
BYTE g_glyphs2[0x7389A8] = {0};
BYTE g_glyphs1[0x8700]   = {0};

int   g_fogMode    = 0;
int   g_fogEnabled = 0;
DWORD g_fogColor   = 0xFFFFFFFF;
float g_fogDensity = 0.33f;
float g_fogStart   = 0.0f;
float g_fogEnd     = 1.0f;

// --- OpenGL 3.3 Core 2D quad/line/font pipeline ---
namespace noah::gl {

GLuint uploadRGBA(const uint8_t* rgba, int w, int h, bool linear);
void   deleteTexture(GLuint tex);

struct Vertex2D {
    float x, y;
    float u, v;
    float r, g, b, a;
};

static GLuint s_prog = 0;
static GLuint s_vao  = 0;
static GLuint s_vbo  = 0;
static GLuint s_whiteTex = 0;
static GLint  s_uScreen = -1;
static GLint  s_uTex    = -1;
static bool   s_glReady = false;

static GLuint compileShader(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
        std::fprintf(stderr, "[NOAH GL] Shader compile error: %s\n", log);
    }
    return sh;
}

static void ensureGL() {
    if (s_glReady) return;
    static const char* kVS = R"GLSL(
        #version 330 core
        layout(location = 0) in vec2 aPos;
        layout(location = 1) in vec2 aUV;
        layout(location = 2) in vec4 aCol;
        uniform vec2 uScreen;
        out vec2 vUV;
        out vec4 vCol;
        void main() {
            vec2 ndc = vec2((aPos.x / uScreen.x) * 2.0 - 1.0,
                            1.0 - (aPos.y / uScreen.y) * 2.0);
            gl_Position = vec4(ndc, 0.0, 1.0);
            vUV = aUV;
            vCol = aCol;
        }
    )GLSL";

    static const char* kFS = R"GLSL(
        #version 330 core
        in vec2 vUV;
        in vec4 vCol;
        uniform sampler2D uTex;
        out vec4 oColor;
        void main() {
            vec4 tex = texture(uTex, vUV);
            oColor = tex * vCol;
            if (oColor.a < 0.004) discard;
        }
    )GLSL";

    GLuint vs = compileShader(GL_VERTEX_SHADER, kVS);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFS);
    s_prog = glCreateProgram();
    glAttachShader(s_prog, vs);
    glAttachShader(s_prog, fs);
    glLinkProgram(s_prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    s_uScreen = glGetUniformLocation(s_prog, "uScreen");
    s_uTex    = glGetUniformLocation(s_prog, "uTex");

    glGenVertexArrays(1, &s_vao);
    glGenBuffers(1, &s_vbo);
    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex2D) * 6, nullptr, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)(4 * sizeof(float)));
    glBindVertexArray(0);

    uint8_t white[4] = {255, 255, 255, 255};
    s_whiteTex = uploadRGBA(white, 1, 1, false);
    s_glReady = true;
}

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
    ensureGL();
    Vertex2D verts[6] = {
        {x0, y0, u0, v0, r, g, b, a},
        {x1, y1, u1, v0, r, g, b, a},
        {x2, y2, u1, v1, r, g, b, a},
        {x0, y0, u0, v0, r, g, b, a},
        {x2, y2, u1, v1, r, g, b, a},
        {x3, y3, u0, v1, r, g, b, a},
    };

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(s_prog);
    glUniform2f(s_uScreen, 640.0f, 480.0f);
    glUniform1i(s_uTex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex ? tex : s_whiteTex);

    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

static void drawQuad(GLuint tex, float x0, float y0, float x1, float y1,
                     float u0, float v0, float u1, float v1,
                     float r, float g, float b, float a, bool additive = false) {
    drawQuad4(tex, x0, y0, x1, y0, x1, y1, x0, y1, u0, v0, u1, v1, r, g, b, a, additive);
}

static void drawTriangle2D(const CScreenVertex* v) {
    ensureGL();
    Vertex2D verts[3];
    for (int i = 0; i < 3; ++i) {
        float r, g, b, a;
        unpackARGB(v[i].color, r, g, b, a);
        verts[i] = {v[i].sx, v[i].sy, 0.0f, 0.0f, r, g, b, a};
    }
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(s_prog);
    glUniform2f(s_uScreen, 640.0f, 480.0f);
    glUniform1i(s_uTex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s_whiteTex);
    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void drawFullscreenTexture(GLuint tex, int /*texW*/, int /*texH*/) {
    drawQuad(tex, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, false);
}

static void drawLine2D(float x0, float y0, float x1, float y1, DWORD color) {
    ensureGL();
    float r, g, b, a;
    unpackARGB(color, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    Vertex2D verts[2] = {
        {x0, y0, 0.0f, 0.0f, r, g, b, a},
        {x1, y1, 0.0f, 0.0f, r, g, b, a},
    };
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(s_prog);
    glUniform2f(s_uScreen, 640.0f, 480.0f);
    glUniform1i(s_uTex, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, s_whiteTex);
    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_LINES, 0, 2);
    glBindVertexArray(0);
}

// Glyph texture scratch for native bitmap font rendering
static GLuint s_glyphTex = 0;

static void drawGlyphBitmap(int x, int y, int w, int h, const uint8_t* alphaBuf,
                            int r, int g, int b, int clip, int screenH) {
    if (w <= 0 || h <= 0) return;
    ensureGL();
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4, 0);
    for (int yy = 0; yy < h; ++yy) {
        if (clip && (y + yy) < (screenH - 0x75)) continue;
        for (int xx = 0; xx < w; ++xx) {
            uint8_t aa = alphaBuf[yy * w + xx];
            size_t idx = (static_cast<size_t>(yy) * w + xx) * 4;
            rgba[idx + 0] = 255;
            rgba[idx + 1] = 255;
            rgba[idx + 2] = 255;
            rgba[idx + 3] = aa;
        }
    }
    if (!s_glyphTex) {
        glGenTextures(1, &s_glyphTex);
    }
    glBindTexture(GL_TEXTURE_2D, s_glyphTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    drawQuad(s_glyphTex,
             static_cast<float>(x), static_cast<float>(y),
             static_cast<float>(x + w), static_cast<float>(y + h),
             0.0f, 0.0f, 1.0f, 1.0f,
             static_cast<float>(r) / 255.0f,
             static_cast<float>(g) / 255.0f,
             static_cast<float>(b) / 255.0f,
             1.0f, false);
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
    file.Read(g_glyphs2, sizeof(g_glyphs2));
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
            w += 15;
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
    }
    return S_OK;
}

HRESULT C3dDevice::RestoreSurfaces() { return S_OK; }
HRESULT C3dDevice::FlipToGDISurface(BOOL) { return S_OK; }
HRESULT C3dDevice::ChangeRenderTarget(IDirectDrawSurface4*) { return S_OK; }

HRESULT C3dDevice::ClearViewport() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    return S_OK;
}

HRESULT C3dDevice::ClearZBuffer() {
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
int CRC::BeginScene() {
    int w = 640, h = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &w, &h);
    }
    glViewport(0, 0, w, h);
    g_facesDrawn = 0;
    return 1;
}

void CRC::EndScene() {}

void CRC::Clear(int clearColor) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    if (clearColor) glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    else glClear(GL_DEPTH_BUFFER_BIT);
}

void CRC::Present() {
    g_h.ShowFrame();
}

int  CRC::Lock()   { g_backBufferLocked = 1; return 1; }
void CRC::Unlock() { g_backBufferLocked = 0; }

void CRC::SetFog(int enable) { g_fogEnabled = enable; }
void CRC::ApplyFog() {}

void CRC::Dim(float amount) {
    float alpha = std::clamp(amount, 0.0f, 1.0f);
    noah::gl::drawQuad(0, 0.0f, 0.0f, 640.0f, 480.0f,
                       0.0f, 0.0f, 1.0f, 1.0f,
                       0.0f, 0.0f, 0.0f, alpha, false);
}

void CRC::FillRect(RECT* rect, DWORD color, DWORD /*colourBottom*/) {
    if (!rect) return;
    float r, g, b, a;
    noah::gl::unpackARGB(color, r, g, b, a);
    noah::gl::drawQuad(0,
                       static_cast<float>(rect->left), static_cast<float>(rect->top),
                       static_cast<float>(rect->right), static_cast<float>(rect->bottom),
                       0.0f, 0.0f, 1.0f, 1.0f,
                       r, g, b, a, false);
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

void CRC::DrawPicture(CTexture* tex, int /*alpha*/) {
    if (!tex) return;
    GLuint glTex = ptrToGL(tex->GetTexture());
    if (!glTex) return;
    noah::gl::drawQuad(glTex, 0.0f, 0.0f, 640.0f, 480.0f,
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
    drawActImpl(x, y, act, spr, action, motion, scale, angle, color, false);
}

void CRC::DrawAct2(int x, int y, CActRes* act, CSprRes* spr, int action, int motion,
                   float scale, int angle, DWORD color, int /*zWrite*/) {
    drawActImpl(x, y, act, spr, action, motion, scale, angle, color, true);
}

static void drawStringImpl(CRC* rc, int x, int y, const char* text, int clip,
                           int r, int g, int b, bool invert) {
    if (!text) return;
    while (*text) {
        BYTE c = static_cast<BYTE>(*text++);
        if (c & 0x80) {
            BYTE trail = static_cast<BYTE>(*text);
            if (!trail) break;
            text++;
            if (c >= 0x81) {
                int glyph = SjisGlyph(c, trail);
                int dr = invert ? (255 - r) : r;
                int dg = invert ? (255 - g) : g;
                int db = invert ? (255 - b) : b;
                rc->DrawGlyph2(x, y, glyph, dr, dg, db, clip);
            }
            x += 15;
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

void CRC::DrawMovie(RECT*, IDirect3DTexture2*, IDirect3DTexture2*, float, DWORD) {}
int  CRC::SaveRect(int, int, int, int, int) { return 1; }
int  CRC::RestoreRect(int, int, int, int, int) { return 1; }
HRESULT CRC::MakeThumbnail() { return S_OK; }

// 3D scene bucket flushes (Step 4: OpenGL 3D shaders)
void CRC::DrawSky(float, float, CTexture*) {}
void CRC::Flush() { FreeBuckets(); }
void CRC::FlushPass0() {}
void CRC::FlushPass1() {}
void CRC::FlushQueued(int) {}
void CRC::FreeBuckets() {}
void CRC::DrawBlended() {}
void CRC::DrawCutoutFaces() {}
void CRC::DrawDepthSprites() {}
void CRC::DrawHighlights() {}
void CRC::DrawOverlay() {}
void CRC::DrawRotatedQuads() {}
void CRC::DrawRotatedQuads2() {}
void CRC::DrawRotatedSprites() {}
void CRC::DrawShadows() {}
void CRC::DrawSortedEffects() {}
void CRC::DrawSortedParticles() {}
void CRC::DrawTranslucentFaces() {}
void CRC::DrawWhiteModels() {}

// --- CRC565 / CRC555 concrete virtuals ---
static void drawBitmapCommon(int x, int y, CBitmapRes* bmp, int /*scale*/, float r, float g, float b, float a) {
    if (!bmp || bmp->m_width <= 0 || bmp->m_height <= 0) return;
    int w = bmp->m_width;
    int h = bmp->m_height;
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4, 0);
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
                    rgba[dst + 0] = pr;
                    rgba[dst + 1] = pg;
                    rgba[dst + 2] = pb;
                    rgba[dst + 3] = pa;
                }
            } else if (op == 2) {
                for (int i = 0; i < count && cx < w; ++i, ++cx) {
                    WORD px = static_cast<WORD>(p[0] | (p[1] << 8));
                    p += 2;
                    size_t dst = (static_cast<size_t>(row) * w + cx) * 4;
                    rgba[dst + 0] = static_cast<uint8_t>(((px >> 11) & 0x1F) * 255 / 31);
                    rgba[dst + 1] = static_cast<uint8_t>(((px >> 5) & 0x3F) * 255 / 63);
                    rgba[dst + 2] = static_cast<uint8_t>((px & 0x1F) * 255 / 31);
                    rgba[dst + 3] = 255;
                }
            } else if (op == 3) {
                for (int i = 0; i < count && cx < w; ++i, ++cx) {
                    uint8_t pa = *p++;
                    size_t dst = (static_cast<size_t>(row) * w + cx) * 4;
                    rgba[dst + 0] = 255;
                    rgba[dst + 1] = 255;
                    rgba[dst + 2] = 255;
                    rgba[dst + 3] = pa;
                }
            } else {
                break;
            }
        }
    }
    GLuint tex = noah::gl::uploadRGBA(rgba.data(), w, h, false);
    noah::gl::drawQuad(tex, static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(x + w), static_cast<float>(y + h),
                       0.0f, 0.0f, 1.0f, 1.0f, r, g, b, a, false);
    noah::gl::deleteTexture(tex);
}

static void drawGlyph2Common(int x, int y, int glyph, int r, int g, int b, int clip, int screenH) {
    if (glyph < 0) return;
    size_t base = static_cast<size_t>(glyph) * 0x144;
    if (base + 16 * 18 > sizeof(g_glyphs2)) return;
    uint8_t alpha[16 * 18];
    for (int yy = 0; yy < 18; ++yy) {
        for (int cx = 0; cx < 16; ++cx) {
            alpha[yy * 16 + cx] = g_glyphs2[base + cx * 0x12 + yy];
        }
    }
    noah::gl::drawGlyphBitmap(x, y, 16, 18, alpha, r, g, b, clip, screenH);
}

static void drawGlyph1Common(int x, int y, int ch, int r, int g, int b, int clip, int screenH) {
    int c = ch & 0x7F;
    int adv = g_charWidths[c];
    if (adv <= 0 || adv > 15) return;
    size_t base = static_cast<size_t>(c) * 0x10E;
    if (base + static_cast<size_t>(adv) * 18 > sizeof(g_glyphs1)) return;
    std::vector<uint8_t> alpha(static_cast<size_t>(adv) * 18);
    for (int yy = 0; yy < 18; ++yy) {
        for (int cx = 0; cx < adv; ++cx) {
            alpha[static_cast<size_t>(yy) * adv + cx] = g_glyphs1[base + cx * 0x12 + yy];
        }
    }
    noah::gl::drawGlyphBitmap(x, y, adv, 18, alpha.data(), r, g, b, clip, screenH);
}

int  CRC565::SaveScreenshot(const char*) { return 1; }
void CRC565::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale) {
    drawBitmapCommon(x, y, bmp, scale, 1.0f, 1.0f, 1.0f, 1.0f);
}
void CRC565::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale) {
    float r, g, b, a;
    noah::gl::unpackARGB(rgb, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    drawBitmapCommon(x, y, bmp, scale, r, g, b, a);
}
int  CRC565::SaveThumbnail(const char*) { return 1; }
void CRC565::DrawThumbnail(int, int, const char*) {}
void CRC565::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip) {
    drawGlyph2Common(x, y, glyph, r, g, b, clip, m_height);
}
void CRC565::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}
void CRC565::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}

int  CRC555::SaveScreenshot(const char*) { return 1; }
void CRC555::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale) {
    drawBitmapCommon(x, y, bmp, scale, 1.0f, 1.0f, 1.0f, 1.0f);
}
void CRC555::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale) {
    float r, g, b, a;
    noah::gl::unpackARGB(rgb, r, g, b, a);
    if (a == 0.0f) a = 1.0f;
    drawBitmapCommon(x, y, bmp, scale, r, g, b, a);
}
int  CRC555::SaveThumbnail(const char*) { return 1; }
void CRC555::DrawThumbnail(int, int, const char*) {}
void CRC555::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip) {
    drawGlyph2Common(x, y, glyph, r, g, b, clip, m_height);
}
void CRC555::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}
void CRC555::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip) {
    drawGlyph1Common(x, y, ch, r, g, b, clip, m_height);
}

CRC::CRC() { ResetClip(); }
CRC::~CRC() { FreeBuckets(); }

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
