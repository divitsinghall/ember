#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "camera.h"
#include "model.h"
#include "shader.h"

#include <glm/glm.hpp>

#include <cstdio>
#include <exception>
#include <string>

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

static void runFrameLoop(GLFWwindow* window, const Shader& shader, const Model& model)
{
    const glm::vec3 lightDirection = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));
    const glm::vec3 lightColor = glm::vec3(1.0f);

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
        float aspect = static_cast<float>(width) / static_cast<float>(height);

        glViewport(0, 0, width, height);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        shader.setMat4("view", camera.viewMatrix());
        shader.setMat4("projection", camera.projectionMatrix(aspect));
        shader.setVec3("lightDirection", lightDirection);
        shader.setVec3("lightColor", lightColor);
        model.draw(shader);
#ifndef NDEBUG
        checkGlError("forward");
#endif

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

    glEnable(GL_DEPTH_TEST);

    // The shader and model live inside the try block so their GL objects are freed before glfwTerminate.
    int exitCode = 0;
    try {
        Shader shader("shaders/basic.vert", "shaders/basic.frag");
        Model model(modelPath);
        runFrameLoop(window, shader, model);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
