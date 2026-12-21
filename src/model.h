#pragma once

#include "mesh.h"
#include "shader.h"
#include "texture.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

struct Frustum;

class Model {
public:
    explicit Model(const std::string& path);

    // Skips meshes whose bounding box is outside frustum, unless frustum is null. Returns how many meshes were drawn.
    int draw(const Shader& shader, const Frustum* frustum) const;
    int meshCount() const;
    // World-space bounding sphere of every drawn primitive.
    glm::vec3 boundsCenter() const;
    float boundsRadius() const;

private:
    struct Material {
        const Texture* baseColor;
        const Texture* metallicRoughness;
        const Texture* normal;
        const Texture* occlusion;
        const Texture* emissive;
        glm::vec4 baseColorFactor;
        float metallicFactor;
        float roughnessFactor;
        glm::vec3 emissiveFactor;
        float alphaCutoff;
        bool doubleSided;
    };

    struct DrawItem {
        std::unique_ptr<Mesh> mesh;
        glm::mat4 transform;
        const Material* material;
        // World-space axis-aligned bounding box. The scene never moves, so it is computed once at load.
        glm::vec3 boundsCenter;
        glm::vec3 boundsExtents;
    };

    // Stand in for missing textures; the glTF factors then give the final value.
    Texture m_white;
    Texture m_flatNormal;
    std::vector<std::unique_ptr<Texture>> m_textures;
    std::vector<Material> m_materials;
    std::vector<DrawItem> m_drawItems;
    glm::vec3 m_boundsCenter = glm::vec3(0.0f);
    float m_boundsRadius = 0.0f;
};
