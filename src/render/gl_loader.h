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
// Non-Windows: every GL entry point is resolved at runtime through
// SDL_GL_GetProcAddress, so the same calls work against either a desktop
// OpenGL 3.3 Core context or an OpenGL ES 3.0 context (e.g. Raspberry Pi
// V3D, Mali, Adreno), whichever Platform::Init managed to create. The
// desktop headers are used only for prototypes and enums; ES 3.0 is a
// subset of GL 3.3 for everything NOAH uses.
#if defined(__ANDROID__)
// Android has no desktop GL headers; ES 3.0 covers everything NOAH calls.
#include <GLES3/gl3.h>
#else
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#endif

#define NOAH_GL_FUNCS(X) \
    X(glActiveTexture) \
    X(glAttachShader) \
    X(glBindBuffer) \
    X(glBindTexture) \
    X(glBindVertexArray) \
    X(glBlendFunc) \
    X(glBlendFuncSeparate) \
    X(glBufferData) \
    X(glClear) \
    X(glClearColor) \
    X(glColorMask) \
    X(glCompileShader) \
    X(glCopyTexImage2D) \
    X(glCreateProgram) \
    X(glCreateShader) \
    X(glDeleteShader) \
    X(glDeleteTextures) \
    X(glDepthFunc) \
    X(glDepthMask) \
    X(glDisable) \
    X(glDrawArrays) \
    X(glEnable) \
    X(glEnableVertexAttribArray) \
    X(glFinish) \
    X(glGenBuffers) \
    X(glGenTextures) \
    X(glGenVertexArrays) \
    X(glGetProgramInfoLog) \
    X(glGetProgramiv) \
    X(glGetShaderInfoLog) \
    X(glGetShaderiv) \
    X(glGetString) \
    X(glGetUniformLocation) \
    X(glIsTexture) \
    X(glLinkProgram) \
    X(glPixelStorei) \
    X(glReadBuffer) \
    X(glReadPixels) \
    X(glScissor) \
    X(glShaderSource) \
    X(glTexImage2D) \
    X(glTexParameteri) \
    X(glTexSubImage2D) \
    X(glUniform1f) \
    X(glUniform1i) \
    X(glUniform2f) \
    X(glUniform3f) \
    X(glUseProgram) \
    X(glVertexAttribPointer) \
    X(glViewport)

#define NOAH_GL_DECL(name) \
    using noah_##name##_t = decltype(&::name); \
    extern noah_##name##_t noah_##name;
NOAH_GL_FUNCS(NOAH_GL_DECL)
#undef NOAH_GL_DECL

namespace noah::gl {
bool loadFunctions();
}

#define glActiveTexture           noah_glActiveTexture
#define glAttachShader            noah_glAttachShader
#define glBindBuffer              noah_glBindBuffer
#define glBindTexture             noah_glBindTexture
#define glBindVertexArray         noah_glBindVertexArray
#define glBlendFunc               noah_glBlendFunc
#define glBlendFuncSeparate       noah_glBlendFuncSeparate
#define glBufferData              noah_glBufferData
#define glClear                   noah_glClear
#define glClearColor              noah_glClearColor
#define glColorMask               noah_glColorMask
#define glCompileShader           noah_glCompileShader
#define glCopyTexImage2D          noah_glCopyTexImage2D
#define glCreateProgram           noah_glCreateProgram
#define glCreateShader            noah_glCreateShader
#define glDeleteShader            noah_glDeleteShader
#define glDeleteTextures          noah_glDeleteTextures
#define glDepthFunc               noah_glDepthFunc
#define glDepthMask               noah_glDepthMask
#define glDisable                 noah_glDisable
#define glDrawArrays              noah_glDrawArrays
#define glEnable                  noah_glEnable
#define glEnableVertexAttribArray noah_glEnableVertexAttribArray
#define glFinish                  noah_glFinish
#define glGenBuffers              noah_glGenBuffers
#define glGenTextures             noah_glGenTextures
#define glGenVertexArrays         noah_glGenVertexArrays
#define glGetProgramInfoLog       noah_glGetProgramInfoLog
#define glGetProgramiv            noah_glGetProgramiv
#define glGetShaderInfoLog        noah_glGetShaderInfoLog
#define glGetShaderiv             noah_glGetShaderiv
#define glGetString               noah_glGetString
#define glGetUniformLocation      noah_glGetUniformLocation
#define glIsTexture               noah_glIsTexture
#define glLinkProgram             noah_glLinkProgram
#define glPixelStorei             noah_glPixelStorei
#define glReadBuffer              noah_glReadBuffer
#define glReadPixels              noah_glReadPixels
#define glScissor                 noah_glScissor
#define glShaderSource            noah_glShaderSource
#define glTexImage2D              noah_glTexImage2D
#define glTexParameteri           noah_glTexParameteri
#define glTexSubImage2D           noah_glTexSubImage2D
#define glUniform1f               noah_glUniform1f
#define glUniform1i               noah_glUniform1i
#define glUniform2f               noah_glUniform2f
#define glUniform3f               noah_glUniform3f
#define glUseProgram              noah_glUseProgram
#define glVertexAttribPointer     noah_glVertexAttribPointer
#define glViewport                noah_glViewport
#endif

namespace noah::gl {
// True when the current context is OpenGL ES (set by Platform::Init).
extern bool g_isGLES;
inline bool isGLES() { return g_isGLES; }
}
