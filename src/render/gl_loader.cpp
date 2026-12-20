#include "render/gl_loader.h"

#if defined(_WIN32)
#include <SDL3/SDL_video.h>
#include <cstdio>

#define NOAH_GL_DEF(type, name) type noah_##name = nullptr;
NOAH_GL_FUNCS(NOAH_GL_DEF)
#undef NOAH_GL_DEF

namespace noah::gl {
bool loadFunctions() {
    bool ok = true;
#define NOAH_GL_LOAD(type, name) \
    noah_##name = reinterpret_cast<type>(SDL_GL_GetProcAddress(#name)); \
    if (!noah_##name) { std::fprintf(stderr, "NOAH: missing GL proc %s\n", #name); ok = false; }
    NOAH_GL_FUNCS(NOAH_GL_LOAD)
#undef NOAH_GL_LOAD
    return ok;
}
}
#endif
