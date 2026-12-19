#ifndef NOAH_RENDERER_H
#define NOAH_RENDERER_H

namespace noah {

class Renderer {
public:
    Renderer() = default;
    ~Renderer() = default;

    bool Init(int width, int height);
    void Resize(int width, int height);
    void BeginFrame(float r, float g, float b, float a = 1.0f);
    void EndFrame();

private:
    int m_width = 0;
    int m_height = 0;
};

} // namespace noah

#endif // NOAH_RENDERER_H
