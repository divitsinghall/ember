#include "renderer.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

#ifndef NDEBUG
void checkGlError(const char* passName)
{
    GLenum error = glGetError();
    while (error != GL_NO_ERROR) {
        std::fprintf(stderr, "GL error 0x%04X after pass '%s'\n", error, passName);
        error = glGetError();
    }
}
#endif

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
    for (int i = 0; i < maxPointLights / 2; ++i) {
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

// LearnOpenGL "Shadow Mapping" uses a hand-picked orthographic box; fitting it around the model's
// bounding sphere covers any model, from the 2 m helmet to the 30 m Sponza, without per-model constants.
static glm::mat4 lightSpaceMatrix(const Model& model, glm::vec3 direction)
{
    glm::vec3 center = model.boundsCenter();
    float radius = model.boundsRadius();
    glm::vec3 eye = center - direction * radius;

    // lookAt cannot build a view that looks along its own up vector, which happens at 90 degrees elevation.
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
    if (std::abs(direction.y) > 0.99f) {
        up = glm::vec3(0.0f, 0.0f, 1.0f);
    }
    glm::mat4 view = glm::lookAt(eye, center, up);
    glm::mat4 projection = glm::ortho(-radius, radius, -radius, radius, 0.0f, 2.0f * radius);
    return projection * view;
}

// The direction the light travels, from the sky toward the scene.
static glm::vec3 lightDirection(const RenderSettings& settings)
{
    float azimuth = glm::radians(settings.lightAzimuth);
    float elevation = glm::radians(settings.lightElevation);
    glm::vec3 towardLight = glm::vec3(std::cos(elevation) * std::cos(azimuth),
                                      std::sin(elevation),
                                      std::cos(elevation) * std::sin(azimuth));
    return -towardLight;
}

Renderer::Renderer(int shadowMapSize)
    : m_shadowShader("shaders/shadow.vert", "shaders/shadow.frag")
    , m_pbrShader("shaders/pbr.vert", "shaders/pbr.frag")
    , m_tonemapShader("shaders/tonemap.vert", "shaders/tonemap.frag")
    , m_shadowMapSize(shadowMapSize)
    , m_shadowMap(shadowMapSize, shadowMapSize, FramebufferKind::DepthOnly)
    , m_fullscreenQuad(makeFullscreenQuad())
    , m_pointLights(makePointLights())
{
}

int Renderer::render(const Model& model, const Camera& camera, const RenderSettings& settings, GpuTimer& timer, int width, int height)
{
    // main skips frames while minimized, so this never builds a 0 x 0 framebuffer.
    if (width != m_hdrWidth || height != m_hdrHeight) {
        m_hdrBuffer = std::make_unique<Framebuffer>(width, height, FramebufferKind::HdrColor);
        m_hdrWidth = width;
        m_hdrHeight = height;
    }

    glm::vec3 direction = lightDirection(settings);
    glm::mat4 lightSpace = lightSpaceMatrix(model, direction);

    if (settings.shadowsEnabled) {
        timer.begin(GpuPassShadow);
        m_shadowMap.bind();
        glViewport(0, 0, m_shadowMapSize, m_shadowMapSize);
        glEnable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);
        m_shadowShader.use();
        m_shadowShader.setMat4("lightSpaceMatrix", lightSpace);
        // Not culled against the camera: meshes outside the view can still cast shadows into it.
        model.draw(m_shadowShader, nullptr);
        timer.end();
#ifndef NDEBUG
        checkGlError("shadow");
#endif
    }

    float aspect = static_cast<float>(width) / static_cast<float>(height);
    glViewport(0, 0, width, height);

    timer.begin(GpuPassForward);
    m_hdrBuffer->bind();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pbrShader.use();
    m_pbrShader.setMat4("view", camera.viewMatrix());
    m_pbrShader.setMat4("projection", camera.projectionMatrix(aspect));
    m_pbrShader.setVec3("lightDirection", direction);
    m_pbrShader.setVec3("lightColor", settings.lightColor * settings.lightIntensity);
    m_pbrShader.setVec3("cameraPosition", camera.position());
    m_pbrShader.setInt("pointLightCount", settings.pointLightCount);
    for (int i = 0; i < settings.pointLightCount; ++i) {
        std::string prefix = "pointLights[" + std::to_string(i) + "]";
        m_pbrShader.setVec3(prefix + ".position", m_pointLights[static_cast<std::size_t>(i)].position);
        m_pbrShader.setVec3(prefix + ".color", m_pointLights[static_cast<std::size_t>(i)].color);
    }
    m_pbrShader.setInt("shadowsEnabled", static_cast<int>(settings.shadowsEnabled));
    m_pbrShader.setMat4("lightSpaceMatrix", lightSpace);
    m_pbrShader.setFloat("shadowBias", settings.shadowBias);
    // Units 0 to 4 hold the material textures that Model::draw binds.
    m_pbrShader.setInt("shadowMap", 5);
    m_shadowMap.bindDepthTexture(5);
    Frustum frustum = camera.frustum(aspect);
    const Frustum* cullFrustum = nullptr;
    if (settings.cullingEnabled) {
        cullFrustum = &frustum;
    }
    int meshesDrawn = model.draw(m_pbrShader, cullFrustum);
    timer.end();
#ifndef NDEBUG
    checkGlError("forward");
#endif

    // The quad covers every pixel, so the screen needs no clear and no depth test.
    timer.begin(GpuPassTonemap);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    m_tonemapShader.use();
    m_tonemapShader.setInt("hdrTexture", 0);
    m_tonemapShader.setFloat("exposure", settings.exposure);
    m_hdrBuffer->bindColorTexture(0);
    m_fullscreenQuad->draw();
    timer.end();
#ifndef NDEBUG
    checkGlError("tonemap");
#endif
    return meshesDrawn;
}
