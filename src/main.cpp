#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "benchmark.h"
#include "camera.h"
#include "gpu_timer.h"
#include "model.h"
#include "renderer.h"
#include "ui.h"

#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

struct CommandLine {
    std::string modelPath = "assets/models/DamagedHelmet/DamagedHelmet.gltf";
    bool bench = false;
    int frames = 500;
    std::string outPath = "results.csv";
    int shadowSize = 2048;
    bool culling = true;
};

// Returns 0 when text is not a whole number from 1 to 1000000. The upper limit keeps 10 x frames inside an int.
static int parsePositiveInt(const char* text)
{
    char* end = nullptr;
    long value = std::strtol(text, &end, 10);
    if (end == text || *end != '\0' || value < 1 || value > 1000000) {
        return 0;
    }
    return static_cast<int>(value);
}

static bool parseCommandLine(int argc, char** argv, CommandLine& commandLine)
{
    bool haveModelPath = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        bool hasValue = i + 1 < argc;
        if (arg == "--bench") {
            commandLine.bench = true;
        } else if (arg == "--no-cull") {
            commandLine.culling = false;
        } else if (arg == "--frames" && hasValue) {
            ++i;
            commandLine.frames = parsePositiveInt(argv[i]);
            if (commandLine.frames == 0) {
                return false;
            }
        } else if (arg == "--out" && hasValue) {
            ++i;
            commandLine.outPath = argv[i];
        } else if (arg == "--shadow-size" && hasValue) {
            ++i;
            commandLine.shadowSize = parsePositiveInt(argv[i]);
            if (commandLine.shadowSize == 0) {
                return false;
            }
        } else if (!haveModelPath && !arg.empty() && arg[0] != '-') {
            commandLine.modelPath = arg;
            haveModelPath = true;
        } else {
            return false;
        }
    }
    return true;
}

static void runFrameLoop(GLFWwindow* window, Renderer& renderer, Ui& ui, const Model& model)
{
    Camera camera;
    RenderSettings settings;
    GpuTimer timer;
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float deltaTime = static_cast<float>(now - lastTime);
        lastTime = now;

        // Framebuffer size is in pixels, which differs from window size on high-DPI screens.
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEvents();
            continue;
        }

        if (!ui.wantsInput()) {
            camera.update(window, deltaTime);
        }
        int meshesDrawn = renderer.render(model, camera, settings, timer, width, height);
        timer.begin(GpuPassUi);
        ui.draw(settings, timer, deltaTime * 1000.0f, meshesDrawn, model.meshCount());
        timer.end();
#ifndef NDEBUG
        checkGlError("ui");
#endif
        timer.endFrame();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

int main(int argc, char** argv)
{
    CommandLine commandLine;
    if (!parseCommandLine(argc, argv, commandLine)) {
        std::fprintf(stderr, "Usage: ember [path/to/model.gltf] [--shadow-size N] [--bench [--frames N] [--out results.csv] [--no-cull]]\n");
        return 1;
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    int windowWidth = 1280;
    int windowHeight = 720;
    if (commandLine.bench) {
        // On a Retina display the framebuffer would be twice the window size; benchmark numbers must be for 1920 x 1080 pixels.
        glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_FALSE);
        windowWidth = benchmarkWidth;
        windowHeight = benchmarkHeight;
    }
    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Ember", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "Failed to create an OpenGL 4.1 core window\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::fprintf(stderr, "Failed to load OpenGL functions\n");
        glfwTerminate();
        return 1;
    }

    // The renderer, model and UI live inside the try block so their GL objects are freed before glfwTerminate.
    int exitCode = 0;
    try {
        Renderer renderer(commandLine.shadowSize);
        Model model(commandLine.modelPath);
        if (commandLine.bench) {
            BenchmarkOptions options{commandLine.modelPath, commandLine.shadowSize, commandLine.culling,
                                     commandLine.frames, commandLine.outPath};
            if (!runBenchmark(window, renderer, model, options)) {
                exitCode = 1;
            }
        } else {
            Ui ui(window);
            runFrameLoop(window, renderer, ui, model);
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
