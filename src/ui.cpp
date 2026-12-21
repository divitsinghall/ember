#include "ui.h"

#include "gpu_timer.h"
#include "renderer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/gtc/type_ptr.hpp>

Ui::Ui(GLFWwindow* window)
{
    ImGui::CreateContext();
    // Otherwise ImGui writes imgui.ini into the working directory, which is the repo root.
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 410");
}

Ui::~Ui()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

bool Ui::wantsInput() const
{
    const ImGuiIO& io = ImGui::GetIO();
    return io.WantCaptureMouse || io.WantCaptureKeyboard;
}

void Ui::draw(RenderSettings& settings, const GpuTimer& timer, float cpuFrameMs, int meshesDrawn, int meshCount)
{
    const char* passNames[GpuPassCount] = {"Shadow", "Forward", "Tonemap", "UI"};

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // AlwaysClamp also limits values typed in with Ctrl+Click, so the point light count can never exceed the shader's array.
    const ImGuiSliderFlags clamp = ImGuiSliderFlags_AlwaysClamp;

    // Sliders take about two thirds of the width, so 400 leaves room for the longest label. A height of 0 fits the contents.
    ImGui::SetNextWindowSize(ImVec2(400.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Settings");
    ImGui::SliderFloat("Light azimuth", &settings.lightAzimuth, 0.0f, 360.0f, "%.0f deg", clamp);
    ImGui::SliderFloat("Light elevation", &settings.lightElevation, 0.0f, 90.0f, "%.0f deg", clamp);
    ImGui::ColorEdit3("Light color", glm::value_ptr(settings.lightColor));
    ImGui::SliderFloat("Light intensity", &settings.lightIntensity, 0.0f, 10.0f, "%.2f", clamp);
    ImGui::SliderFloat("Exposure", &settings.exposure, 0.1f, 10.0f, "%.2f", clamp | ImGuiSliderFlags_Logarithmic);
    ImGui::SliderInt("Point lights", &settings.pointLightCount, 0, maxPointLights, "%d", clamp);
    ImGui::Checkbox("Shadows", &settings.shadowsEnabled);
    ImGui::SliderFloat("Shadow bias", &settings.shadowBias, 0.0f, 0.02f, "%.4f", clamp);
    ImGui::Checkbox("Frustum culling", &settings.cullingEnabled);
    ImGui::Text("Meshes: %d drawn, %d culled", meshesDrawn, meshCount - meshesDrawn);

    ImGui::SeparatorText("Timings");
    ImGui::Text("CPU frame: %.2f ms", cpuFrameMs);
    for (int pass = 0; pass < GpuPassCount; ++pass) {
        ImGui::Text("GPU %s: %.2f ms", passNames[pass], timer.milliseconds(static_cast<GpuPass>(pass)));
    }
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
