#pragma once

#include "mesh.h"
#include "shader.h"
#include "texture.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

class Model {
public:
    explicit Model(const std::string& path);

    void draw(const Shader& shader) const;

private:
    struct DrawItem {
        std::unique_ptr<Mesh> mesh;
        glm::mat4 transform;
        const Texture* baseColor;
    };

    std::vector<DrawItem> m_drawItems;
    std::vector<std::unique_ptr<Texture>> m_textures;
};
