#include "platform/platform.h"

#include <SDL3/SDL.h>
#include "render/gl_loader.h"
#include <cstdio>

namespace noah {

Platform::~Platform()
{
    Shutdown();
}

bool Platform::Init(const WindowConfig& config)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS)) {
        std::fprintf(stderr, "NOAH: SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    m_sdlInitialized = true;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL;
    if (config.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }

    m_window = SDL_CreateWindow(config.title.c_str(), config.width, config.height, flags);
    if (!m_window) {
        std::fprintf(stderr, "NOAH: SDL_CreateWindow failed: %s\n", SDL_GetError());
        Shutdown();
        return false;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(m_window);
    if (!ctx) {
        std::fprintf(stderr, "NOAH: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        Shutdown();
        return false;
    }
    m_glContext = ctx;

    SDL_GL_MakeCurrent(m_window, ctx);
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
