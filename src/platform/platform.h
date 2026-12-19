#ifndef NOAH_PLATFORM_H
#define NOAH_PLATFORM_H

#include <cstdint>
#include <string>

struct SDL_Window;

namespace noah {

struct WindowConfig {
    std::string title = "NOAH - Arcturus";
    int width = 800;
    int height = 600;
    bool fullscreen = false;
    bool vsync = true;
};

class Platform {
public:
    Platform() = default;
    ~Platform();

    Platform(const Platform&) = delete;
    Platform& operator=(const Platform&) = delete;

    bool Init(const WindowConfig& config);
    void Shutdown();

    bool PollEvents();
    void SwapBuffers();

    uint64_t GetTicksMs() const;
    void SleepMs(uint32_t ms) const;

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }
    SDL_Window* GetWindow() const { return m_window; }

private:
    SDL_Window* m_window = nullptr;
    void* m_glContext = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_sdlInitialized = false;
};

} // namespace noah

#endif // NOAH_PLATFORM_H
