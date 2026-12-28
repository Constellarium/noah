#include "platform/platform.h"

#include <SDL3/SDL.h>
#include "noah_icon_png.h"
#include "render/gl_loader.h"
#include <cstdio>
#include <vector>

namespace noah {

Platform::~Platform()
{
    Shutdown();
}

bool Platform::Init(const WindowConfig& config)
{
#if defined(__ANDROID__)
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
        std::fprintf(stderr, "NOAH: SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    m_sdlInitialized = true;

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL;
#if defined(__ANDROID__)
    flags |= SDL_WINDOW_FULLSCREEN;
#endif
    if (config.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }

    // Desktop OpenGL 3.3 Core first, then OpenGL ES 3.0 on GPUs that cannot
    // provide it (Raspberry Pi 4 V3D stops at desktop GL 3.1). NOAH_GLES=1
    // skips straight to ES.
    struct GLRequest { int major, minor, profile; const char* name; };
    const GLRequest desktop{3, 3, SDL_GL_CONTEXT_PROFILE_CORE, "OpenGL 3.3 Core"};
    const GLRequest gles{3, 0, SDL_GL_CONTEXT_PROFILE_ES, "OpenGL ES 3.0"};
    std::vector<GLRequest> attempts;
#if defined(__ANDROID__)
    attempts.push_back(gles);
#elif !defined(_WIN32)
    const char* forceEs = SDL_getenv("NOAH_GLES");
    if (!(forceEs && forceEs[0] == '1')) attempts.push_back(desktop);
    attempts.push_back(gles);
#else
    attempts.push_back(desktop);
#endif

    SDL_GLContext ctx = nullptr;
    for (const GLRequest& req : attempts) {
        SDL_GL_ResetAttributes();
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, req.major);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, req.minor);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, req.profile);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        // The EGL/GLX config is chosen when the window is created.
        m_window = SDL_CreateWindow(config.title.c_str(), config.width, config.height, flags);
        if (!m_window) {
            std::fprintf(stderr, "NOAH: SDL_CreateWindow failed: %s\n", SDL_GetError());
            Shutdown();
            return false;
        }

        ctx = SDL_GL_CreateContext(m_window);
        if (ctx) {
            noah::gl::g_isGLES = (req.profile == SDL_GL_CONTEXT_PROFILE_ES);
            break;
        }
        std::fprintf(stderr, "NOAH: %s context unavailable: %s\n", req.name, SDL_GetError());
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    if (!ctx) {
        std::fprintf(stderr, "NOAH: SDL_GL_CreateContext failed: no usable OpenGL context\n");
        Shutdown();
        return false;
    }
    m_glContext = ctx;

    SDL_GL_MakeCurrent(m_window, ctx);
    if (SDL_IOStream* io = SDL_IOFromConstMem(noah_icon_png, noah_icon_png_size)) {
        if (SDL_Surface* icon = SDL_LoadPNG_IO(io, true)) {
            SDL_SetWindowIcon(m_window, icon);
            SDL_DestroySurface(icon);
        }
    }
    if (!noah::gl::loadFunctions()) {
        std::fprintf(stderr, "NOAH: failed to load OpenGL functions\n");
        Shutdown();
        return false;
    }
    SDL_GL_SetSwapInterval(config.vsync ? 1 : 0);
    SDL_GetWindowSizeInPixels(m_window, &m_width, &m_height);
    SDL_HideCursor();
    return true;
}

void Platform::Shutdown()
{
    SDL_ShowCursor();
    if (m_glContext) {
        SDL_GL_DestroyContext(static_cast<SDL_GLContext>(m_glContext));
        m_glContext = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    if (m_sdlInitialized) {
        SDL_Quit();
        m_sdlInitialized = false;
    }
}

bool Platform::PollEvents()
{
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_EVENT_QUIT:
            return false;
        case SDL_EVENT_KEY_DOWN:
            if (ev.key.key == SDLK_ESCAPE) {
                return false;
            }
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            m_width = ev.window.data1;
            m_height = ev.window.data2;
            break;
        default:
            break;
        }
    }
    return true;
}

void Platform::SwapBuffers()
{
    if (m_window) {
        SDL_GL_SwapWindow(m_window);
    }
}

uint64_t Platform::GetTicksMs() const
{
    return SDL_GetTicks();
}

void Platform::SleepMs(uint32_t ms) const
{
    SDL_Delay(ms);
}

} // namespace noah
