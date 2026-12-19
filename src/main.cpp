#include "platform/platform.h"
#include "render/renderer.h"

#include <cstdio>
#include <cstring>

int main(int argc, char* argv[])
{
    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke-test") == 0) {
            smokeTest = true;
        }
    }

    noah::Platform platform;
    noah::WindowConfig config;
    if (!platform.Init(config)) {
        return 1;
    }

    noah::Renderer renderer;
    if (!renderer.Init(platform.GetWidth(), platform.GetHeight())) {
        return 1;
    }

    int lastW = platform.GetWidth();
    int lastH = platform.GetHeight();

    while (platform.PollEvents()) {
        int curW = platform.GetWidth();
        int curH = platform.GetHeight();
        if (curW != lastW || curH != lastH) {
            renderer.Resize(curW, curH);
            lastW = curW;
            lastH = curH;
        }

        renderer.BeginFrame(0.06f, 0.08f, 0.12f, 1.0f);
        renderer.EndFrame();
        platform.SwapBuffers();

        if (smokeTest) {
            break;
        }
    }

    return 0;
}
