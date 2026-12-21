#pragma once

struct GLFWwindow;
struct RenderSettings;
class GpuTimer;

// Owns the Dear ImGui context and its GLFW and OpenGL backends.
class Ui {
public:
    explicit Ui(GLFWwindow* window);
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    // True while the panel is using the mouse or keyboard, so the camera should ignore them.
    bool wantsInput() const;
    // Draws the settings panel over the current framebuffer; edits apply from the next frame.
    void draw(RenderSettings& settings, const GpuTimer& timer, float cpuFrameMs, int meshesDrawn, int meshCount);
};
