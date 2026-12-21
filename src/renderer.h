#pragma once

#include "camera.h"
#include "framebuffer.h"
#include "mesh.h"
#include "model.h"
#include "shader.h"

#include <glm/glm.hpp>

#include <memory>
#include <vector>

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
};

class Renderer {
public:
    Renderer();

    // width and height are the window's framebuffer size in pixels and must be non-zero.
    void render(const Model& model, const Camera& camera, int width, int height);

private:
    Shader m_shadowShader;
    Shader m_pbrShader;
    Shader m_tonemapShader;
    Framebuffer m_shadowMap;
    std::unique_ptr<Mesh> m_fullscreenQuad;
    std::vector<PointLight> m_pointLights;
    std::unique_ptr<Framebuffer> m_hdrBuffer;
    int m_hdrWidth = 0;
    int m_hdrHeight = 0;
};
