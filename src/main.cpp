#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "camera.h"
#include "gpu_timer.h"
#include "model.h"
#include "renderer.h"
#include "ui.h"

#include <cstdio>
#include <exception>
#include <string>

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
        renderer.render(model, camera, settings, timer, width, height);
        timer.begin(GpuPassUi);
        ui.draw(settings, timer, deltaTime * 1000.0f);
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
    if (argc > 2) {
        std::fprintf(stderr, "Usage: ember [path/to/model.gltf]\n");
        return 1;
    }
    std::string modelPath = "assets/models/DamagedHelmet/DamagedHelmet.gltf";
    if (argc == 2) {
        modelPath = argv[1];
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Ember", nullptr, nullptr);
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
        Renderer renderer;
        Model model(modelPath);
        Ui ui(window);
        runFrameLoop(window, renderer, ui, model);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
