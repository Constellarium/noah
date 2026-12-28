#include "platform/settings.h"
#include "render3d_gl.h"
#include "App.h"
#include "Texture.h"
#include "Sprite.h"
#include "render/gl_loader.h"
#include <string>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <vector>

extern float g_brightness;
extern int g_facesDrawn;

int g_zBufferSort = 0;
int g_fogRender = 1;
int g_m = 1; // 1 = nearest/point filtering off by default
int g_noahSpriteFilter = 0;
int g_noahTextureFilter = 0;

namespace noah::gl {

namespace {

struct Vertex3D {
    float sx, sy, sz, rhw;
    float u, v;
    float r, g, b, a;
};

GLuint s_prog3d = 0;
GLuint s_vao3d = 0;
GLuint s_vbo3d = 0;
GLuint s_whiteTex3d = 0;

GLint s_uScreen    = -1;
GLint s_uTex       = -1;
GLint s_uAlphaRef  = -1;
GLint s_uFogEnable = -1;
GLint s_uFogColor  = -1;
GLint s_uFogStart  = -1;
GLint s_uFogEnd    = -1;

std::vector<Vertex3D> s_batch;

GLuint compileShader3D(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
        std::fprintf(stderr, "noah: 3D shader compile error: %s\n", log);
    }
    return sh;
}

void ensure3DInit() {
    if (s_prog3d) return;

    const char* vsBody = R"GLSL(
layout(location = 0) in vec4 aPosRhw;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aCol;
uniform vec2 uScreen;
out vec2 vUV;
out vec4 vCol;
out float vEyeZ;
void main() {
    float rhw = (aPosRhw.w > 1e-6) ? aPosRhw.w : 1.0;
    float w = 1.0 / rhw;
    float ndcX = (aPosRhw.x / uScreen.x) * 2.0 - 1.0;
    float ndcY = 1.0 - (aPosRhw.y / uScreen.y) * 2.0;
    float ndcZ = clamp(aPosRhw.z, 0.0, 1.0) * 2.0 - 1.0;
    gl_Position = vec4(ndcX * w, ndcY * w, ndcZ * w, w);
    vUV = aUV;
    vCol = aCol;
    vEyeZ = w;
}
)GLSL";

    const char* fsBody = R"GLSL(
in vec2 vUV;
in vec4 vCol;
in float vEyeZ;
uniform sampler2D uTex;
uniform float uAlphaRef;
uniform int uFogEnable;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
out vec4 FragColor;
void main() {
    vec4 tex = texture(uTex, vUV);
    vec4 col = tex * vCol;
    if (uAlphaRef >= 0.0 && col.a < uAlphaRef) {
        discard;
    }
    if (uFogEnable != 0 && uFogEnd > uFogStart) {
        float f = clamp((uFogEnd - vEyeZ) / (uFogEnd - uFogStart), 0.0, 1.0);
        col.rgb = mix(uFogColor, col.rgb, f);
    }
    FragColor = col;
}
)GLSL";

    const char* header = noah::gl::isGLES()
        ? "#version 300 es\nprecision highp float;\nprecision highp int;\n"
        : "#version 330 core\n";
    const std::string vsStr = std::string(header) + vsBody;
    const std::string fsStr = std::string(header) + fsBody;
    const char* vsSrc = vsStr.c_str();
    const char* fsSrc = fsStr.c_str();

    GLuint vs = compileShader3D(GL_VERTEX_SHADER, vsSrc);
    GLuint fs = compileShader3D(GL_FRAGMENT_SHADER, fsSrc);
    s_prog3d = glCreateProgram();
    glAttachShader(s_prog3d, vs);
    glAttachShader(s_prog3d, fs);
    glLinkProgram(s_prog3d);
    GLint linked = 0;
    glGetProgramiv(s_prog3d, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024];
        glGetProgramInfoLog(s_prog3d, sizeof(log), nullptr, log);
        std::fprintf(stderr, "noah: 3D program link error: %s\n", log);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);

    s_uScreen    = glGetUniformLocation(s_prog3d, "uScreen");
    s_uTex       = glGetUniformLocation(s_prog3d, "uTex");
    s_uAlphaRef  = glGetUniformLocation(s_prog3d, "uAlphaRef");
    s_uFogEnable = glGetUniformLocation(s_prog3d, "uFogEnable");
    s_uFogColor  = glGetUniformLocation(s_prog3d, "uFogColor");
    s_uFogStart  = glGetUniformLocation(s_prog3d, "uFogStart");
    s_uFogEnd    = glGetUniformLocation(s_prog3d, "uFogEnd");

    glGenVertexArrays(1, &s_vao3d);
    glGenBuffers(1, &s_vbo3d);
    glBindVertexArray(s_vao3d);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo3d);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), reinterpret_cast<void*>(4 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), reinterpret_cast<void*>(6 * sizeof(float)));
    glBindVertexArray(0);

    uint8_t white[4] = {255, 255, 255, 255};
    glGenTextures(1, &s_whiteTex3d);
    glBindTexture(GL_TEXTURE_2D, s_whiteTex3d);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace

void draw3DTriangles(GLuint tex, const CScreenVertex* verts, size_t vertCount, const State3D& state) {
    if (!verts || vertCount < 3) return;
    ensure3DInit();

    s_batch.resize(vertCount);
    for (size_t i = 0; i < vertCount; ++i) {
        const CScreenVertex& src = verts[i];
        Vertex3D& dst = s_batch[i];
        dst.sx  = src.sx;
        dst.sy  = src.sy;
        dst.sz  = depthFromRhwClamped(src.rhw);
        dst.rhw = src.rhw;
        dst.u   = src.tu;
        dst.v   = src.tv;
        dst.a   = static_cast<float>((src.color >> 24) & 0xFF) / 255.0f;
        dst.r   = static_cast<float>((src.color >> 16) & 0xFF) / 255.0f;
        dst.g   = static_cast<float>((src.color >> 8)  & 0xFF) / 255.0f;
        dst.b   = static_cast<float>( src.color        & 0xFF) / 255.0f;
    }

    glUseProgram(s_prog3d);
    glDisable(GL_CULL_FACE);

    if (state.depthTest) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(state.depthFunc);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    glDepthMask(state.depthWrite ? GL_TRUE : GL_FALSE);

    switch (state.blend) {
        case BlendMode3D::None:
            glDisable(GL_BLEND);
            break;
        case BlendMode3D::Alpha:
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case BlendMode3D::Additive:
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            break;
    }

    float sw = (state.screenW > 0) ? static_cast<float>(state.screenW) : 640.0f;
    float sh = (state.screenH > 0) ? static_cast<float>(state.screenH) : 480.0f;
    glUniform2f(s_uScreen, sw, sh);
    glUniform1i(s_uTex, 0);
    glUniform1f(s_uAlphaRef, state.alphaRef);

    bool fogOn = state.fog && g_fogRender && g_fogEnabled && noah::settings::current().fogEnabled;
    glUniform1i(s_uFogEnable, fogOn ? 1 : 0);
    if (fogOn) {
        float fr = static_cast<float>((g_fogColor >> 16) & 0xFF) / 255.0f;
        float fg = static_cast<float>((g_fogColor >> 8)  & 0xFF) / 255.0f;
        float fb = static_cast<float>( g_fogColor        & 0xFF) / 255.0f;
        float start = g_fogStart * 0.6f * (FAR_PLANE - CLIP_NEAR) + CLIP_NEAR;
        float fe    = (FAR_PLANE - CLIP_NEAR) * g_fogEnd + CLIP_NEAR;
        glUniform3f(s_uFogColor, fr, fg, fb);
        glUniform1f(s_uFogStart, start);
        glUniform1f(s_uFogEnd, fe);
    }

    GLuint bindTex = tex ? tex : s_whiteTex3d;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bindTex);
    bool wantLinear = state.isSprite
        ? (noah::settings::current().spriteFilter == noah::FilterMode::Linear)
        : (state.linear && noah::settings::current().textureFilter == noah::FilterMode::Linear);
    GLint filter = wantLinear ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);

    glBindVertexArray(s_vao3d);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo3d);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(s_batch.size() * sizeof(Vertex3D)),
                 s_batch.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(s_batch.size()));
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    // Restore clean state so 2D UI draws are unaffected.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
}

static float s_screen2DW = 640.0f;
static float s_screen2DH = 480.0f;

void setScreenSize2D(float w, float h) {
    s_screen2DW = (w > 0.0f) ? w : 640.0f;
    s_screen2DH = (h > 0.0f) ? h : 480.0f;
}

void draw2DPrimitives(GLenum mode, GLuint tex, const Vertex2D* verts, size_t vertCount,
                      bool additive, bool linear) {
    if (!verts || vertCount == 0) return;
    ensure3DInit();

    s_batch.resize(vertCount);
    for (size_t i = 0; i < vertCount; ++i) {
        const Vertex2D& src = verts[i];
        Vertex3D& dst = s_batch[i];
        dst.sx  = src.x;
        dst.sy  = src.y;
        dst.sz  = 0.0f;
        dst.rhw = 1.0f;
        dst.u   = src.u;
        dst.v   = src.v;
        dst.r   = src.r;
        dst.g   = src.g;
        dst.b   = src.b;
        dst.a   = src.a;
    }

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, additive ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA,
                        GL_ZERO, GL_ONE);

    glUseProgram(s_prog3d);
    glUniform2f(s_uScreen, s_screen2DW, s_screen2DH);
    glUniform1i(s_uTex, 0);
    glUniform1f(s_uAlphaRef, -1.0f);
    glUniform1i(s_uFogEnable, 0);

    GLuint bindTex = tex ? tex : s_whiteTex3d;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bindTex);
    if (tex) {
        GLint f = (linear && noah::settings::current().spriteFilter == noah::FilterMode::Linear) ? GL_LINEAR : GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
    }

    glBindVertexArray(s_vao3d);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo3d);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(s_batch.size() * sizeof(Vertex3D)),
                 s_batch.data(), GL_STREAM_DRAW);
    glDrawArrays(mode, 0, static_cast<GLsizei>(s_batch.size()));
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDepthMask(GL_TRUE);
}

} // namespace noah::gl

static inline GLuint ptrToGL(IDirect3DTexture2* p) {
    return static_cast<GLuint>(reinterpret_cast<uintptr_t>(p));
}

static inline float degToRad(float deg) {
    return deg * (3.14159265358979323846f / 180.0f);
}

static inline void appendQuadAsTris(std::vector<CScreenVertex>& out, const CScreenVertex q[4]) {
    // D3DPT_TRIANGLESTRIP (0,1,2,3) -> triangles (0,1,2) and (1,3,2)
    out.push_back(q[0]);
    out.push_back(q[1]);
    out.push_back(q[2]);
    out.push_back(q[1]);
    out.push_back(q[3]);
    out.push_back(q[2]);
}

static inline void fillRectQuadXY(CScreenVertex vtx[4], float left, float top, float right, float bottom, int rotation) {
    if (rotation != 0) {
        float c = std::cos(degToRad(static_cast<float>(rotation)));
        float s = std::sin(degToRad(static_cast<float>(rotation)));
        float w = right - left;
        float h = bottom - top;
        float cx = w * 0.5f + left;
        float cy = h * 0.5f + top;
        float x1 = -w * 0.5f;
        float y1 = -h * 0.5f;
        float x2 =  w * 0.5f;
        float y2 =  h * 0.5f;
        vtx[0].sx = x1 * c - y1 * s + cx; vtx[0].sy = x1 * s + y1 * c + cy;
        vtx[1].sx = x2 * c - y1 * s + cx; vtx[1].sy = x2 * s + y1 * c + cy;
        vtx[2].sx = x1 * c - y2 * s + cx; vtx[2].sy = x1 * s + y2 * c + cy;
        vtx[3].sx = x2 * c - y2 * s + cx; vtx[3].sy = x2 * s + y2 * c + cy;
    } else {
        vtx[0].sx = left;  vtx[0].sy = top;
        vtx[1].sx = right; vtx[1].sy = top;
        vtx[2].sx = left;  vtx[2].sy = bottom;
        vtx[3].sx = right; vtx[3].sy = bottom;
    }
}

void CRC::SetFog(int enable) {
    g_fogEnabled = enable;
    m_fogDirty = 1;
}

void CRC::ApplyFog() {
    m_fogDirty = 0;
}

void CRC::FlushPass0() {
    g_textures.FlushQueues(this, 0);
}

void CRC::FlushPass1() {
    g_textures.FlushQueues(this, 1);
}

void CRC::FlushQueued(int blend) {
    // Store depth-write preference via blend flag on a small thread-local or pass directly:
    // FlushQueuesAlpha reads g_alphaDepthWrite (or blend != 0).
    // In original display.cpp:1636, FlushQueued(blend) sets ZWRITEENABLE = (blend != 0) then calls FlushQueuesAlpha.
    extern int g_noahAlphaZWrite;
    g_noahAlphaZWrite = (blend != 0) ? 1 : 0;
    g_textures.FlushQueuesAlpha(this);
    g_noahAlphaZWrite = 1;
}

void CRC::DrawCutoutFaces() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = 240.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_cutoutTris) {
        CTexture* tex = kv.first;
        auto& tris = kv.second;
        if (!tex || tris.empty()) continue;
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& t : tris) {
            batch.push_back(t.v[0]);
            batch.push_back(t.v[1]);
            batch.push_back(t.v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
    }
    m_cutoutTris.clear();
}

void CRC::DrawBlended() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_blendTris) {
        CTexture* tex = kv.first;
        auto& tris = kv.second;
        if (!tex || tris.empty()) continue;
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& t : tris) {
            batch.push_back(t.v[0]);
            batch.push_back(t.v[1]);
            batch.push_back(t.v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
    }
    m_blendTris.clear();
}

void CRC::DrawTranslucentFaces() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = 1.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_alphaTris) {
        CTexture* tex = kv.first;
        auto& tris = kv.second;
        if (!tex || tris.empty()) continue;
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& t : tris) {
            batch.push_back(t.v[0]);
            batch.push_back(t.v[1]);
            batch.push_back(t.v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
    }
    m_alphaTris.clear();
}

void CRC::DrawWhiteModels() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LESS;
    st.alphaRef   = 1.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_whiteTris) {
        GLuint glTex = ptrToGL(kv.first);
        auto& tris = kv.second;
        if (tris.empty()) continue;
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& t : tris) {
            batch.push_back(t.v[0]);
            batch.push_back(t.v[1]);
            batch.push_back(t.v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(glTex, batch.data(), batch.size(), st);
    }
    m_whiteTris.clear();
}

void CRC::DrawSortedEffects() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_ALWAYS;
    st.alphaRef   = 1.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_effectTris) {
        CTexture* tex = kv.first;
        auto& tris = kv.second;
        if (!tex || tris.empty()) continue;
        std::multimap<float, const CEffectTri*> sorted;
        for (const auto& t : tris) sorted.insert({t.v[0].rhw, &t});
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& entry : sorted) {
            batch.push_back(entry.second->v[0]);
            batch.push_back(entry.second->v[1]);
            batch.push_back(entry.second->v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
    }
    m_effectTris.clear();
}

void CRC::DrawSortedParticles() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = 1.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    for (auto& kv : m_particleTris) {
        CTexture* tex = kv.first;
        auto& tris = kv.second;
        if (!tex || tris.empty()) continue;
        std::multimap<float, const CParticleTri*> sorted;
        for (const auto& t : tris) sorted.insert({t.v[0].rhw, &t});
        batch.clear();
        batch.reserve(tris.size() * 3);
        for (const auto& entry : sorted) {
            batch.push_back(entry.second->v[0]);
            batch.push_back(entry.second->v[1]);
            batch.push_back(entry.second->v[2]);
            g_facesDrawn++;
        }
        noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
    }
    m_particleTris.clear();
}

void CRC::DrawHighlights() {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_EQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Additive;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    if (!m_flatTris.empty()) {
        std::vector<CScreenVertex> batch;
        batch.reserve(m_flatTris.size() * 3);
        for (CFlatTri* ft : m_flatTris) {
            if (!ft) continue;
            for (int i = 0; i < 3; ++i) {
                CScreenVertex sv{};
                sv.sx = ft->v[i].sx;
                sv.sy = ft->v[i].sy;
                sv.sz = ft->v[i].sz;
                sv.rhw = ft->v[i].rhw;
                sv.color = ft->v[i].color;
                sv.specular = ft->v[i].specular;
                sv.tu = 0.0f;
                sv.tv = 0.0f;
                batch.push_back(sv);
            }
            g_facesDrawn++;
            delete ft;
        }
        m_flatTris.clear();
        noah::gl::draw3DTriangles(0, batch.data(), batch.size(), st);
    }

    if (!m_highlightTris.empty()) {
        std::vector<CScreenVertex> batch;
        for (auto& kv : m_highlightTris) {
            CTexture* tex = kv.first;
            auto& tris = kv.second;
            if (!tex || tris.empty()) continue;
            batch.clear();
            batch.reserve(tris.size() * 3);
            for (const auto& t : tris) {
                batch.push_back(t.v[0]);
                batch.push_back(t.v[1]);
                batch.push_back(t.v[2]);
                g_facesDrawn++;
            }
            noah::gl::draw3DTriangles(ptrToGL(tex->m_texture), batch.data(), batch.size(), st);
        }
        m_highlightTris.clear();
    }
}

void CRC::DrawDepthSprites() {
    if (m_depthSprites.empty()) return;

    std::multimap<float, const CDepthSprite*> sorted;
    for (const auto& ds : m_depthSprites) {
        sorted.insert({ds.rhw, &ds});
    }

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = 240.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.linear     = true;
    st.isSprite   = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    batch.reserve(6);

    for (const auto& entry : sorted) {
        const CDepthSprite* s = entry.second;
        if (!s->frame) continue;
        GLuint glTex = ptrToGL(s->frame->m_decal.m_texture);
        if (!glTex) continue;

        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s->left, s->top, s->right, s->bottom, s->rotation);

        DWORD col = s->colour;
        vtx[0].rhw = s->rhwHead; vtx[0].tu = 0.0f; vtx[0].tv = 0.0f; vtx[0].color = col;
        vtx[1].rhw = s->rhwHead; vtx[1].tu = 1.0f; vtx[1].tv = 0.0f; vtx[1].color = col;
        vtx[2].rhw = s->rhw;     vtx[2].tu = 0.0f; vtx[2].tv = 1.0f; vtx[2].color = col;
        vtx[3].rhw = s->rhw;     vtx[3].tu = 1.0f; vtx[3].tv = 1.0f; vtx[3].color = col;

        batch.clear();
        appendQuadAsTris(batch, vtx);

        if (s->tinted) {
            DWORD alphaByte = (s->colour >> 24) & 0xFF;
            if (alphaByte == 0) continue;
            // Match retail display.cpp: pass 1 draws the textured sprite with s->colour
            // (so it both tints and fades with alphaByte) using ALPHAREF = alphaByte,
            // and pass 2 overlays flat s->colour on the silhouette with ZFUNC = EQUAL.
            st.alphaRef = (static_cast<float>(alphaByte) - 0.5f) / 255.0f;
            st.depthFunc = GL_LEQUAL;
            noah::gl::draw3DTriangles(glTex, batch.data(), batch.size(), st);

            st.alphaRef = -1.0f;
            st.depthFunc = GL_EQUAL;
            noah::gl::draw3DTriangles(0, batch.data(), batch.size(), st);
            st.depthFunc = GL_LEQUAL;
            st.alphaRef = 240.0f / 255.0f;
        } else {
            st.alphaRef = 240.0f / 255.0f;
            st.depthFunc = GL_LEQUAL;
            noah::gl::draw3DTriangles(glTex, batch.data(), batch.size(), st);
        }
        g_facesDrawn++;
    }
    m_depthSprites.clear();
}

void CRC::DrawShadows() {
    if (m_shadows.empty()) return;

    std::multimap<float, const CShadowPiece*> sorted;
    for (const auto& sp : m_shadows) {
        sorted.insert({sp.rhwBottom, &sp});
    }

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = false;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    GLuint curTex = 0;

    auto flushBatch = [&]() {
        if (!batch.empty() && curTex) {
            noah::gl::draw3DTriangles(curTex, batch.data(), batch.size(), st);
        }
        batch.clear();
    };

    for (const auto& entry : sorted) {
        const CShadowPiece* s = entry.second;
        if (!s->frame) continue;
        GLuint glTex = ptrToGL(s->frame->m_decal.m_texture);
        if (!glTex) continue;
        if (glTex != curTex) {
            flushBatch();
            curTex = glTex;
        }
        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s->left, s->top, s->right, s->bottom, 0);
        vtx[0].rhw = s->rhwTop;    vtx[0].tu = 0.0f; vtx[0].tv = 0.0f; vtx[0].color = s->colour;
        vtx[1].rhw = s->rhwTop;    vtx[1].tu = 1.0f; vtx[1].tv = 0.0f; vtx[1].color = s->colour;
        vtx[2].rhw = s->rhwBottom; vtx[2].tu = 0.0f; vtx[2].tv = 1.0f; vtx[2].color = s->colour;
        vtx[3].rhw = s->rhwBottom; vtx[3].tu = 1.0f; vtx[3].tv = 1.0f; vtx[3].color = s->colour;
        appendQuadAsTris(batch, vtx);
        g_facesDrawn++;
    }
    flushBatch();
    m_shadows.clear();
}

void CRC::DrawRotatedQuads() {
    if (m_texQuads.empty()) return;

    std::multimap<float, const CTexQuad*> sorted;
    for (const auto& q : m_texQuads) {
        sorted.insert({q.rhw, &q});
    }

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = false;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    GLuint curTex = 0;

    auto flushBatch = [&]() {
        if (!batch.empty() && curTex) {
            noah::gl::draw3DTriangles(curTex, batch.data(), batch.size(), st);
        }
        batch.clear();
    };

    for (const auto& entry : sorted) {
        const CTexQuad* s = entry.second;
        if (!s->tex) continue;
        GLuint glTex = ptrToGL(s->tex->m_texture);
        if (!glTex) continue;
        if (glTex != curTex) {
            flushBatch();
            curTex = glTex;
        }
        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s->left, s->top, s->right, s->bottom, s->rotation);
        vtx[0].rhw = s->rhw; vtx[0].tu = 0.0f; vtx[0].tv = 0.0f; vtx[0].color = s->colour;
        vtx[1].rhw = s->rhw; vtx[1].tu = 1.0f; vtx[1].tv = 0.0f; vtx[1].color = s->colour;
        vtx[2].rhw = s->rhw; vtx[2].tu = 0.0f; vtx[2].tv = 1.0f; vtx[2].color = s->colour;
        vtx[3].rhw = s->rhw; vtx[3].tu = 1.0f; vtx[3].tv = 1.0f; vtx[3].color = s->colour;
        appendQuadAsTris(batch, vtx);
        g_facesDrawn++;
    }
    flushBatch();
    m_texQuads.clear();
}

void CRC::DrawRotatedQuads2() {
    if (m_rgbaSprites.empty()) return;

    std::multimap<float, const CRgbaPiece*> sorted;
    for (const auto& p : m_rgbaSprites) {
        sorted.insert({p.rhw, &p});
    }

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = false;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    GLuint curTex = 0;

    auto flushBatch = [&]() {
        if (!batch.empty() && curTex) {
            noah::gl::draw3DTriangles(curTex, batch.data(), batch.size(), st);
        }
        batch.clear();
    };

    for (const auto& entry : sorted) {
        const CRgbaPiece* s = entry.second;
        if (!s->frame) continue;
        GLuint glTex = ptrToGL(s->frame->m_texture.m_texture);
        if (!glTex) continue;
        if (glTex != curTex) {
            flushBatch();
            curTex = glTex;
        }
        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s->left, s->top, s->right, s->bottom, s->rotation);
        vtx[0].rhw = s->rhwHead; vtx[0].tu = 1.0f; vtx[0].tv = 1.0f; vtx[0].color = s->colour;
        vtx[1].rhw = s->rhwHead; vtx[1].tu = 0.0f; vtx[1].tv = 1.0f; vtx[1].color = s->colour;
        vtx[2].rhw = s->rhw;     vtx[2].tu = 1.0f; vtx[2].tv = 0.0f; vtx[2].color = s->colour;
        vtx[3].rhw = s->rhw;     vtx[3].tu = 0.0f; vtx[3].tv = 0.0f; vtx[3].color = s->colour;
        appendQuadAsTris(batch, vtx);
        g_facesDrawn++;
    }
    flushBatch();
    m_rgbaSprites.clear();
}

void CRC::DrawRotatedSprites() {
    if (m_sprites.empty()) return;

    std::multimap<float, const CSpritePiece*> sorted;
    for (const auto& p : m_sprites) {
        sorted.insert({p.rhw, &p});
    }

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = false;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    GLuint curTex = 0;

    auto flushBatch = [&]() {
        if (!batch.empty() && curTex) {
            noah::gl::draw3DTriangles(curTex, batch.data(), batch.size(), st);
        }
        batch.clear();
    };

    for (const auto& entry : sorted) {
        const CSpritePiece* s = entry.second;
        if (!s->frame) continue;
        GLuint glTex = ptrToGL(s->frame->m_decal.m_texture);
        if (!glTex) continue;
        if (glTex != curTex) {
            flushBatch();
            curTex = glTex;
        }
        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s->left, s->top, s->right, s->bottom, s->rotation);
        vtx[0].rhw = s->rhwHead; vtx[0].tu = 0.0f; vtx[0].tv = 0.0f; vtx[0].color = s->colour;
        vtx[1].rhw = s->rhwHead; vtx[1].tu = 1.0f; vtx[1].tv = 0.0f; vtx[1].color = s->colour;
        vtx[2].rhw = s->rhw;     vtx[2].tu = 0.0f; vtx[2].tv = 1.0f; vtx[2].color = s->colour;
        vtx[3].rhw = s->rhw;     vtx[3].tu = 1.0f; vtx[3].tv = 1.0f; vtx[3].color = s->colour;
        appendQuadAsTris(batch, vtx);
        g_facesDrawn++;
    }
    flushBatch();
    m_sprites.clear();
}

void CRC::DrawOverlay() {
    if (m_overlay.empty()) return;

    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = false;
    st.depthFunc  = GL_ALWAYS;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = false;
    st.linear     = true;
    st.isSprite   = true;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    GLuint curTex = 0;

    auto flushBatch = [&]() {
        if (!batch.empty() && curTex) {
            noah::gl::draw3DTriangles(curTex, batch.data(), batch.size(), st);
        }
        batch.clear();
    };

    for (const auto& s : m_overlay) {
        if (!s.frame) continue;
        GLuint glTex = ptrToGL(s.frame->m_texture.m_texture);
        if (!glTex) continue;
        if (glTex != curTex) {
            flushBatch();
            curTex = glTex;
        }
        CScreenVertex vtx[4]{};
        fillRectQuadXY(vtx, s.left, s.top, s.right, s.bottom, s.rotation);
        vtx[0].rhw = s.rhwHead; vtx[0].tu = 1.0f; vtx[0].tv = 1.0f; vtx[0].color = s.colour;
        vtx[1].rhw = s.rhwHead; vtx[1].tu = 0.0f; vtx[1].tv = 1.0f; vtx[1].color = s.colour;
        vtx[2].rhw = s.rhw;     vtx[2].tu = 1.0f; vtx[2].tv = 0.0f; vtx[2].color = s.colour;
        vtx[3].rhw = s.rhw;     vtx[3].tu = 0.0f; vtx[3].tv = 0.0f; vtx[3].color = s.colour;
        appendQuadAsTris(batch, vtx);
        g_facesDrawn++;
    }
    flushBatch();
    m_overlay.clear();
}

void CRC::DrawSky(float yaw, float pitch, CTexture* tex) {
    if (!tex) return;
    GLuint glTex = ptrToGL(tex->m_texture);
    if (!glTex) return;

    // One copy of the sky covers the screen: 6 columns of 60 degrees and
    // 6 rows of 30 degrees, each cell 1/6 of the screen and 1/6 of the texture.
    const float spanX = 60.0f;
    const float spanY = 30.0f;
    const int nx = 6;
    const int yN = 6;

    yaw = -yaw;
    int xb = (int)yaw / (int)spanX;
    float offX = (yaw - xb * spanX) * m_width / 360.0f;
    pitch = -pitch + 90.0f - spanY;
    int y0 = (int)pitch / (int)spanY;
    float offY = (pitch - y0 * spanY) * m_height / 180.0f;

    noah::gl::State3D st;
    st.depthTest  = false;
    st.depthWrite = false;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::None;
    st.fog        = false;
    st.screenW    = m_width;
    st.screenH    = m_height;

    std::vector<CScreenVertex> batch;
    batch.reserve(static_cast<size_t>((nx + 2) * yN) * 6);

    for (int col = -1; col < nx + 1; ++col) {
        for (int row = 0; row < yN; ++row) {
            CScreenVertex vtx[4]{};
            for (int k = 0; k < 4; ++k) {
                float u = (float)(col + xb + (k & 1)) / (360.0f / spanX);
                float tv = (float)(row + y0 + ((k & 2) >> 1)) / (180.0f / spanY);
                u = u > 1.0f ? u - 1.0f : (u < 0.0f ? u + 1.0f : u);
                tv = tv > 1.0f ? tv - 1.0f : (tv < 0.0f ? tv + 1.0f : tv);
                if (u == 1.0f && !(k & 1))
                    u = 0.0f;
                else if (u == 0.0f && (k & 1))
                    u = 1.0f;
                if (tv == 1.0f && !(k & 2))
                    tv = 0.0f;
                else if (tv == 0.0f && (k & 2))
                    tv = 1.0f;
                vtx[k].sx = (float)(col + (k & 1)) / nx * m_width - offX;
                vtx[k].sy = (float)(row + ((k & 2) >> 1)) / yN * m_height - offY - spanY;
                vtx[k].sz = 1.0f;
                vtx[k].rhw = 1.0f;
                vtx[k].tu = u;
                vtx[k].tv = tv;
                vtx[k].color = 0xFFFFFFFFu;
            }
            appendQuadAsTris(batch, vtx);
        }
    }
    noah::gl::draw3DTriangles(glTex, batch.data(), batch.size(), st);
}

void CRC::FreeBuckets() {
    for (CFlatTri* ft : m_flatTris) delete ft;
    m_flatTris.clear();
    m_cutoutTris.clear();
    m_blendTris.clear();
    m_alphaTris.clear();
    m_whiteTris.clear();
    m_effectTris.clear();
    m_particleTris.clear();
    m_highlightTris.clear();
    m_depthSprites.clear();
    m_shadows.clear();
    m_texQuads.clear();
    m_rgbaSprites.clear();
    m_sprites.clear();
    m_overlay.clear();
}

void CRC::Flush() {
    g_textures.ClearQueues();
    FreeBuckets();
}
