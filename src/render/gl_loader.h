#pragma once

#if defined(_WIN32)
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>

namespace noah::gl {
bool loadFunctions();
}

#define NOAH_GL_FUNCS(X) \
    X(PFNGLACTIVETEXTUREPROC,           glActiveTexture) \
    X(PFNGLATTACHSHADERPROC,            glAttachShader) \
    X(PFNGLBINDBUFFERPROC,              glBindBuffer) \
    X(PFNGLBINDVERTEXARRAYPROC,         glBindVertexArray) \
    X(PFNGLBLENDFUNCSEPARATEPROC,       glBlendFuncSeparate) \
    X(PFNGLBUFFERDATAPROC,              glBufferData) \
    X(PFNGLCOMPILESHADERPROC,           glCompileShader) \
    X(PFNGLCREATEPROGRAMPROC,           glCreateProgram) \
    X(PFNGLCREATESHADERPROC,            glCreateShader) \
    X(PFNGLDELETESHADERPROC,            glDeleteShader) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLGENBUFFERSPROC,              glGenBuffers) \
    X(PFNGLGENVERTEXARRAYSPROC,         glGenVertexArrays) \
    X(PFNGLGETPROGRAMINFOLOGPROC,       glGetProgramInfoLog) \
    X(PFNGLGETPROGRAMIVPROC,            glGetProgramiv) \
    X(PFNGLGETSHADERINFOLOGPROC,        glGetShaderInfoLog) \
    X(PFNGLGETSHADERIVPROC,             glGetShaderiv) \
    X(PFNGLGETUNIFORMLOCATIONPROC,      glGetUniformLocation) \
    X(PFNGLLINKPROGRAMPROC,             glLinkProgram) \
    X(PFNGLSHADERSOURCEPROC,            glShaderSource) \
    X(PFNGLUNIFORM1FPROC,               glUniform1f) \
    X(PFNGLUNIFORM1IPROC,               glUniform1i) \
    X(PFNGLUNIFORM2FPROC,               glUniform2f) \
    X(PFNGLUNIFORM3FPROC,               glUniform3f) \
    X(PFNGLUSEPROGRAMPROC,              glUseProgram) \
    X(PFNGLVERTEXATTRIBPOINTERPROC,     glVertexAttribPointer)

#define NOAH_GL_DECL(type, name) extern type noah_##name;
NOAH_GL_FUNCS(NOAH_GL_DECL)
#undef NOAH_GL_DECL

#define glActiveTexture           noah_glActiveTexture
#define glAttachShader            noah_glAttachShader
#define glBindBuffer              noah_glBindBuffer
#define glBindVertexArray         noah_glBindVertexArray
#define glBlendFuncSeparate       noah_glBlendFuncSeparate
#define glBufferData              noah_glBufferData
#define glCompileShader           noah_glCompileShader
#define glCreateProgram           noah_glCreateProgram
#define glCreateShader            noah_glCreateShader
#define glDeleteShader            noah_glDeleteShader
#define glEnableVertexAttribArray noah_glEnableVertexAttribArray
#define glGenBuffers              noah_glGenBuffers
#define glGenVertexArrays         noah_glGenVertexArrays
#define glGetProgramInfoLog       noah_glGetProgramInfoLog
#define glGetProgramiv            noah_glGetProgramiv
#define glGetShaderInfoLog        noah_glGetShaderInfoLog
#define glGetShaderiv             noah_glGetShaderiv
#define glGetUniformLocation      noah_glGetUniformLocation
#define glLinkProgram             noah_glLinkProgram
#define glShaderSource            noah_glShaderSource
#define glUniform1f               noah_glUniform1f
#define glUniform1i               noah_glUniform1i
#define glUniform2f               noah_glUniform2f
#define glUniform3f               noah_glUniform3f
#define glUseProgram              noah_glUseProgram
#define glVertexAttribPointer     noah_glVertexAttribPointer
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
namespace noah::gl {
inline bool loadFunctions() { return true; }
}
#endif
