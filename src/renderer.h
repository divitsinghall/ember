#pragma once

#include "camera.h"
#include "framebuffer.h"
#include "gpu_timer.h"
#include "mesh.h"
#include "model.h"
#include "shader.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

// Matches MAX_POINT_LIGHTS in shaders/pbr.frag.
constexpr int maxPointLights = 16;

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
};

// Everything the settings panel can change.
struct RenderSettings {
    // Degrees. Azimuth turns around +Y starting at +X toward +Z; elevation is the angle above the horizon.
    float lightAzimuth = 31.0f;
    float lightElevation = 60.0f;
    glm::vec3 lightColor = glm::vec3(1.0f);
    // A lit white surface reflects about 1/pi of the incoming light, so an intensity of 3 makes it reflect about 1.
    float lightIntensity = 3.0f;
    float exposure = 1.0f;
    int pointLightCount = maxPointLights;
    // In light-space depth units. Depth range and texel size both scale with the model's radius, so one value suits both models.
    float shadowBias = 0.007f;
    bool shadowsEnabled = true;
    bool cullingEnabled = true;
};

#ifndef NDEBUG
// Prints every pending GL error together with the pass it followed.
void checkGlError(const char* passName);
#endif

class Renderer {
public:
    // shadowMapSize is the width and height of the square shadow map in texels.
    explicit Renderer(int shadowMapSize);

    // width and height are the window's framebuffer size in pixels and must be non-zero.
    // Returns how many meshes the forward pass drew after frustum culling.
    int render(const Model& model, const Camera& camera, const RenderSettings& settings, GpuTimer& timer, int width, int height);

private:
    Shader m_shadowShader;
    Shader m_pbrShader;
    Shader m_tonemapShader;
    int m_shadowMapSize;
    Framebuffer m_shadowMap;
    std::unique_ptr<Mesh> m_fullscreenQuad;
    std::vector<PointLight> m_pointLights;
    std::unique_ptr<Framebuffer> m_hdrBuffer;
    int m_hdrWidth = 0;
    int m_hdrHeight = 0;
};
