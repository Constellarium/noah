#include "render/gl_loader.h"
#include "render/renderer.h"

#include <SDL3/SDL_opengl.h>
#include <cstdio>

namespace noah {

bool Renderer::Init(int width, int height)
{
    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    std::printf("NOAH: OpenGL %s (%s)\n",
                version ? version : "unknown",
                renderer ? renderer : "unknown");

    Resize(width, height);
    glEnable(GL_DEPTH_TEST);
    return true;
}

void Renderer::Resize(int width, int height)
{
    m_width = width;
    m_height = height;
    glViewport(0, 0, m_width, m_height);
}

void Renderer::BeginFrame(float r, float g, float b, float a)
{
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::EndFrame()
{
}

} // namespace noah
