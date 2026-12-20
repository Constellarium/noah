#pragma once

#include "Common.h"
#include "RC.h"
#include "render/gl_loader.h"
#include <cstddef>

namespace noah::gl {

enum class BlendMode3D {
    None,
    Alpha,      // SRC_ALPHA, ONE_MINUS_SRC_ALPHA
    Additive,   // ONE, ONE
};

struct State3D {
    bool        depthTest  = true;
    bool        depthWrite = true;
    GLenum      depthFunc  = GL_LEQUAL;
    float       alphaRef   = -1.0f; // < 0 disables alpha test; else discard if a < alphaRef
    BlendMode3D blend      = BlendMode3D::Alpha;
    bool        fog        = true;
    bool        linear     = true;
    bool        isSprite   = false;
    int         screenW    = 640;
    int         screenH    = 480;
};

inline float depthFromRhwClamped(float rhw) {
    if (rhw <= 1e-7f) return 1.0f;
    float z = 1.0f / rhw;
    if (z <= NEAR_PLANE) return 0.0f;
    if (z >= FAR_PLANE) return 1.0f;
    float d = FAR_PLANE / (FAR_PLANE - NEAR_PLANE) * (1.0f - NEAR_PLANE * rhw);
    if (d < 0.0f) return 0.0f;
    if (d > 1.0f) return 1.0f;
    return d;
}

struct Vertex2D {
    float x, y;
    float u, v;
    float r, g, b, a;
};

void draw3DTriangles(GLuint tex, const CScreenVertex* verts, size_t vertCount, const State3D& state);
void setScreenSize2D(float w, float h);
void draw2DPrimitives(GLenum mode, GLuint tex, const Vertex2D* verts, size_t vertCount,
                      bool additive = false, bool linear = false);

} // namespace noah::gl
