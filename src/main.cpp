#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "camera.h"

#include <cstdio>

#ifndef NDEBUG
static void checkGlError(const char* passName)
{
    GLenum error = glGetError();
    while (error != GL_NO_ERROR) {
        std::fprintf(stderr, "GL error 0x%04X after pass '%s'\n", error, passName);
        error = glGetError();
    }
}
#endif

int main()
{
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

    Camera camera;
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

        camera.update(window, deltaTime);

        glViewport(0, 0, width, height);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#ifndef NDEBUG
        checkGlError("clear");
#endif

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
