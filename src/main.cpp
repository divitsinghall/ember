#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "camera.h"
#include "framebuffer.h"
#include "mesh.h"
#include "model.h"
#include "shader.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <vector>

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

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
};

// Two rows of eight along Sponza's nave, 1 m above the floor. The four lights at x = +-1.5 also light the helmet at the origin.
static std::vector<PointLight> makePointLights()
{
    const glm::vec3 colors[4] = {
        glm::vec3(4.0f, 3.0f, 2.0f),
        glm::vec3(2.0f, 3.0f, 4.0f),
        glm::vec3(4.0f, 2.0f, 2.0f),
        glm::vec3(2.0f, 4.0f, 2.0f),
    };

    std::vector<PointLight> lights;
    for (int i = 0; i < 8; ++i) {
        float x = -10.5f + 3.0f * static_cast<float>(i);
        lights.push_back(PointLight{glm::vec3(x, 1.0f, -1.5f), colors[i % 4]});
        lights.push_back(PointLight{glm::vec3(x, 1.0f, 1.5f), colors[(i + 2) % 4]});
    }
    return lights;
}

// Covers the screen in clip space; the tonemap shader ignores the normal and tangent.
static std::unique_ptr<Mesh> makeFullscreenQuad()
{
    std::vector<Vertex> vertices = {
        Vertex{glm::vec3(-1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 0.0f), glm::vec4(0.0f)},
        Vertex{glm::vec3(1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 0.0f), glm::vec4(0.0f)},
        Vertex{glm::vec3(1.0f, 1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 1.0f), glm::vec4(0.0f)},
        Vertex{glm::vec3(-1.0f, 1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 1.0f), glm::vec4(0.0f)},
    };
    std::vector<std::uint32_t> indices = {0, 1, 2, 0, 2, 3};
    return std::make_unique<Mesh>(vertices, indices);
}

static void runFrameLoop(GLFWwindow* window, const Shader& pbrShader, const Shader& tonemapShader,
                         const Model& model, const Mesh& fullscreenQuad)
{
    const glm::vec3 lightDirection = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));
    // A lit white surface reflects about 1/pi of the incoming light, so an intensity of 3 makes it reflect about 1.
    const glm::vec3 lightColor = glm::vec3(3.0f);
    const std::vector<PointLight> pointLights = makePointLights();
    const float exposure = 1.0f;

    Camera camera;
    double lastTime = glfwGetTime();
    std::unique_ptr<Framebuffer> hdrBuffer;
    int hdrWidth = 0;
    int hdrHeight = 0;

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

        // Placed after the zero-size check, so minimizing never builds a 0 x 0 framebuffer.
        if (width != hdrWidth || height != hdrHeight) {
            hdrBuffer = std::make_unique<Framebuffer>(width, height);
            hdrWidth = width;
            hdrHeight = height;
        }

        camera.update(window, deltaTime);
        float aspect = static_cast<float>(width) / static_cast<float>(height);
        glViewport(0, 0, width, height);

        hdrBuffer->bind();
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        pbrShader.use();
        pbrShader.setMat4("view", camera.viewMatrix());
        pbrShader.setMat4("projection", camera.projectionMatrix(aspect));
        pbrShader.setVec3("lightDirection", lightDirection);
        pbrShader.setVec3("lightColor", lightColor);
        pbrShader.setVec3("cameraPosition", camera.position());
        pbrShader.setInt("pointLightCount", static_cast<int>(pointLights.size()));
        for (std::size_t i = 0; i < pointLights.size(); ++i) {
            std::string prefix = "pointLights[" + std::to_string(i) + "]";
            pbrShader.setVec3(prefix + ".position", pointLights[i].position);
            pbrShader.setVec3(prefix + ".color", pointLights[i].color);
        }
        model.draw(pbrShader);
#ifndef NDEBUG
        checkGlError("forward");
#endif

        // The quad covers every pixel, so the screen needs no clear and no depth test.
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDisable(GL_DEPTH_TEST);
        tonemapShader.use();
        tonemapShader.setInt("hdrTexture", 0);
        tonemapShader.setFloat("exposure", exposure);
        hdrBuffer->bindColorTexture(0);
        fullscreenQuad.draw();
#ifndef NDEBUG
        checkGlError("tonemap");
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

    // The shaders, model and quad live inside the try block so their GL objects are freed before glfwTerminate.
    int exitCode = 0;
    try {
        Shader pbrShader("shaders/pbr.vert", "shaders/pbr.frag");
        Shader tonemapShader("shaders/tonemap.vert", "shaders/tonemap.frag");
        Model model(modelPath);
        std::unique_ptr<Mesh> fullscreenQuad = makeFullscreenQuad();
        runFrameLoop(window, pbrShader, tonemapShader, model, *fullscreenQuad);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
