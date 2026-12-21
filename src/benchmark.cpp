#include "benchmark.h"

#include "camera.h"
#include "gpu_timer.h"
#include "model.h"
#include "renderer.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <vector>

static const int warmupFrames = 60;
static const int columnCount = 4;
static const char* columnNames[columnCount] = {"cpu_frame_ms", "shadow_ms", "forward_ms", "tonemap_ms"};

#if defined(__APPLE__)
static const char* osName = "macOS";
#elif defined(_WIN32)
static const char* osName = "Windows";
#else
static const char* osName = "Linux";
#endif

static float average(const std::vector<float>& values)
{
    double sum = 0.0;
    for (float value : values) {
        sum += value;
    }
    return static_cast<float>(sum / static_cast<double>(values.size()));
}

// Nearest-rank percentile: the smallest value that at least 95% of the values do not exceed.
static float percentile95(std::vector<float> values)
{
    std::sort(values.begin(), values.end());
    std::size_t rank = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(values.size())));
    return values[rank - 1];
}

static bool writeCsv(const std::string& outPath, const std::vector<std::vector<float>>& columns)
{
    std::ofstream file(outPath);
    if (!file) {
        std::fprintf(stderr, "Cannot open %s for writing\n", outPath.c_str());
        return false;
    }

    char date[16];
    std::time_t now = std::time(nullptr);
    std::strftime(date, sizeof(date), "%Y-%m-%d", std::localtime(&now));
    file << "# GPU: " << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << "\n";
    file << "# OS: " << osName << "\n";
    file << "# Date: " << date << "\n";

    file << "frame";
    for (int column = 0; column < columnCount; ++column) {
        file << "," << columnNames[column];
    }
    file << "\n";
    for (std::size_t row = 0; row < columns[0].size(); ++row) {
        file << row;
        for (int column = 0; column < columnCount; ++column) {
            file << "," << columns[column][row];
        }
        file << "\n";
    }
    return true;
}

bool runBenchmark(GLFWwindow* window, Renderer& renderer, const Model& model, int frames, const std::string& outPath)
{
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    if (width != benchmarkWidth || height != benchmarkHeight) {
        std::fprintf(stderr, "Benchmark needs a %d x %d framebuffer but got %d x %d; use a display the window fits on\n",
                     benchmarkWidth, benchmarkHeight, width, height);
        return false;
    }
    glfwSwapInterval(0);

    // Halfway along Sponza's nave at eye height, looking toward +X, so the -X half of the building is behind the camera.
    Camera camera(glm::vec3(0.0f, 2.0f, 0.0f), 0.0f, 0.0f);
    RenderSettings settings;
    GpuTimer timer;
    std::vector<std::vector<float>> columns(columnCount);

    // A stale timer result repeats an older frame's value, so those frames are not recorded. The cap
    // stops a run where results are almost never ready instead of looping forever.
    int maxFrames = warmupFrames + 10 * frames;
    int recorded = 0;
    int staleFrames = 0;
    double lastTime = glfwGetTime();
    for (int frame = 0; frame < maxFrames && recorded < frames; ++frame) {
        // Measured at the start of this frame, so it is the length of the previous frame, the same frame the GPU results describe.
        double now = glfwGetTime();
        float cpuFrameMs = static_cast<float>((now - lastTime) * 1000.0);
        lastTime = now;

        renderer.render(model, camera, settings, timer, width, height);
        bool fresh = timer.endFrame();
        glfwSwapBuffers(window);
        glfwPollEvents();

        if (frame < warmupFrames) {
            continue;
        }
        if (!fresh) {
            ++staleFrames;
            continue;
        }
        columns[0].push_back(cpuFrameMs);
        columns[1].push_back(timer.milliseconds(GpuPassShadow));
        columns[2].push_back(timer.milliseconds(GpuPassForward));
        columns[3].push_back(timer.milliseconds(GpuPassTonemap));
        ++recorded;
    }

    if (recorded < frames) {
        std::fprintf(stderr, "Only %d of %d frames had GPU timer results ready within %d frames; no CSV written\n",
                     recorded, frames, maxFrames - warmupFrames);
        return false;
    }
    if (!writeCsv(outPath, columns)) {
        return false;
    }

    std::printf("%d frames recorded, %d skipped because a GPU timer result was not ready\n", recorded, staleFrames);
    for (int column = 0; column < columnCount; ++column) {
        std::printf("%-14s average %8.3f ms   p95 %8.3f ms\n", columnNames[column], average(columns[column]),
                    percentile95(columns[column]));
    }
    return true;
}
