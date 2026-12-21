#include "model.h"

#include "camera.h"

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

// Per-triangle tangents from LearnOpenGL "Normal Mapping", summed at vertices shared by several triangles.
static void computeTangents(std::vector<Vertex>& vertices, const std::vector<std::uint32_t>& indices)
{
    std::vector<glm::vec3> tangents(vertices.size(), glm::vec3(0.0f));
    std::vector<glm::vec3> bitangents(vertices.size(), glm::vec3(0.0f));

    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        const Vertex& v0 = vertices[indices[i]];
        const Vertex& v1 = vertices[indices[i + 1]];
        const Vertex& v2 = vertices[indices[i + 2]];

        glm::vec3 edge1 = v1.position - v0.position;
        glm::vec3 edge2 = v2.position - v0.position;
        glm::vec2 deltaUv1 = v1.uv - v0.uv;
        glm::vec2 deltaUv2 = v2.uv - v0.uv;

        // Triangles with zero UV area have no defined tangent; DamagedHelmet has a few.
        float determinant = deltaUv1.x * deltaUv2.y - deltaUv2.x * deltaUv1.y;
        if (std::abs(determinant) < 1e-12f) {
            continue;
        }
        float f = 1.0f / determinant;
        glm::vec3 tangent = f * (deltaUv2.y * edge1 - deltaUv1.y * edge2);
        glm::vec3 bitangent = f * (deltaUv1.x * edge2 - deltaUv2.x * edge1);

        for (std::size_t k = 0; k < 3; ++k) {
            tangents[indices[i + k]] += tangent;
            bitangents[indices[i + k]] += bitangent;
        }
    }

    for (std::size_t i = 0; i < vertices.size(); ++i) {
        glm::vec3 normal = vertices[i].normal;
        // Gram-Schmidt: remove the part along the normal so tangent, bitangent and normal stay orthogonal.
        glm::vec3 tangent = tangents[i] - normal * glm::dot(normal, tangents[i]);

        // A vertex whose triangles all had zero UV area gets any tangent perpendicular to its normal.
        if (glm::length(tangent) < 1e-6f) {
            glm::vec3 axis = glm::vec3(1.0f, 0.0f, 0.0f);
            if (std::abs(normal.x) > 0.9f) {
                axis = glm::vec3(0.0f, 1.0f, 0.0f);
            }
            tangent = axis - normal * glm::dot(normal, axis);
        }

        float handedness = 1.0f;
        if (glm::dot(glm::cross(normal, tangent), bitangents[i]) < 0.0f) {
            handedness = -1.0f;
        }
        vertices[i].tangent = glm::vec4(glm::normalize(tangent), handedness);
    }
}

static std::unique_ptr<Mesh> loadMesh(const cgltf_primitive& primitive)
{
    const cgltf_accessor* position = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
    const cgltf_accessor* normal = cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
    const cgltf_accessor* uv = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0);
    const cgltf_accessor* tangent = cgltf_find_accessor(&primitive, cgltf_attribute_type_tangent, 0);
    if (primitive.type != cgltf_primitive_type_triangles || primitive.indices == nullptr
        || position == nullptr || normal == nullptr || uv == nullptr) {
        throw std::runtime_error("Each primitive needs indexed triangles with POSITION, NORMAL and TEXCOORD_0");
    }

    std::vector<Vertex> vertices(position->count);
    for (cgltf_size i = 0; i < position->count; ++i) {
        cgltf_accessor_read_float(position, i, glm::value_ptr(vertices[i].position), 3);
        cgltf_accessor_read_float(normal, i, glm::value_ptr(vertices[i].normal), 3);
        cgltf_accessor_read_float(uv, i, glm::value_ptr(vertices[i].uv), 2);
        if (tangent != nullptr) {
            cgltf_accessor_read_float(tangent, i, glm::value_ptr(vertices[i].tangent), 4);
        }
    }

    std::vector<std::uint32_t> indices(primitive.indices->count);
    for (cgltf_size i = 0; i < primitive.indices->count; ++i) {
        indices[i] = static_cast<std::uint32_t>(cgltf_accessor_read_index(primitive.indices, i));
    }

    if (tangent == nullptr) {
        computeTangents(vertices, indices);
    }

    return std::make_unique<Mesh>(vertices, indices);
}

static const Texture* textureOrFallback(const cgltf_texture_view& view, const cgltf_data& data,
                                        const std::vector<std::unique_ptr<Texture>>& textures, const Texture& fallback)
{
    if (view.texture == nullptr) {
        return &fallback;
    }
    if (view.texture->image == nullptr) {
        throw std::runtime_error("A texture has no image source");
    }
    std::size_t imageIndex = static_cast<std::size_t>(view.texture->image - data.images);
    return textures[imageIndex].get();
}

Model::Model(const std::string& path)
    : m_white(255, 255, 255)
    , m_flatNormal(128, 128, 255)
{
    cgltf_options options = {};
    cgltf_data* rawData = nullptr;
    if (cgltf_parse_file(&options, path.c_str(), &rawData) != cgltf_result_success) {
        throw std::runtime_error("Failed to parse " + path);
    }
    // Frees the parsed file on every exit path, including the throws below.
    std::unique_ptr<cgltf_data, void (*)(cgltf_data*)> data(rawData, cgltf_free);

    if (cgltf_load_buffers(&options, data.get(), path.c_str()) != cgltf_result_success) {
        throw std::runtime_error("Failed to load buffers for " + path);
    }
    if (cgltf_validate(data.get()) != cgltf_result_success) {
        throw std::runtime_error("Invalid glTF file " + path);
    }

    // glTF stores base color and emissive images in sRGB; normal, metallic-roughness and occlusion images are linear data.
    std::vector<bool> srgbImages(data->images_count, false);
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const cgltf_texture* colorTextures[2] = {
            data->materials[i].pbr_metallic_roughness.base_color_texture.texture,
            data->materials[i].emissive_texture.texture,
        };
        for (const cgltf_texture* texture : colorTextures) {
            if (texture != nullptr && texture->image != nullptr) {
                srgbImages[static_cast<std::size_t>(texture->image - data->images)] = true;
            }
        }
    }

    std::string folder = path.substr(0, path.find_last_of('/') + 1);
    for (cgltf_size i = 0; i < data->images_count; ++i) {
        if (data->images[i].uri == nullptr) {
            throw std::runtime_error("Images in " + path + " must be external files");
        }
        m_textures.push_back(std::make_unique<Texture>(folder + data->images[i].uri, srgbImages[i]));
    }

    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const cgltf_material& source = data->materials[i];
        const cgltf_pbr_metallic_roughness& pbr = source.pbr_metallic_roughness;

        Material material;
        material.baseColor = textureOrFallback(pbr.base_color_texture, *data, m_textures, m_white);
        material.metallicRoughness = textureOrFallback(pbr.metallic_roughness_texture, *data, m_textures, m_white);
        material.normal = textureOrFallback(source.normal_texture, *data, m_textures, m_flatNormal);
        material.occlusion = textureOrFallback(source.occlusion_texture, *data, m_textures, m_white);
        material.emissive = textureOrFallback(source.emissive_texture, *data, m_textures, m_white);
        material.baseColorFactor = glm::make_vec4(pbr.base_color_factor);
        material.metallicFactor = pbr.metallic_factor;
        material.roughnessFactor = pbr.roughness_factor;
        material.emissiveFactor = glm::make_vec3(source.emissive_factor);
        // Alpha never drops below 0, so a cutoff of 0 never discards fragments of opaque materials.
        material.alphaCutoff = 0.0f;
        if (source.alpha_mode == cgltf_alpha_mode_mask) {
            material.alphaCutoff = source.alpha_cutoff;
        }
        material.doubleSided = source.double_sided;
        m_materials.push_back(material);
    }

    glm::vec3 boundsMin = glm::vec3(std::numeric_limits<float>::max());
    glm::vec3 boundsMax = glm::vec3(-std::numeric_limits<float>::max());

    for (cgltf_size n = 0; n < data->nodes_count; ++n) {
        const cgltf_node& node = data->nodes[n];
        if (node.mesh == nullptr) {
            continue;
        }

        float world[16];
        cgltf_node_transform_world(&node, world);
        glm::mat4 transform = glm::make_mat4(world);

        for (cgltf_size p = 0; p < node.mesh->primitives_count; ++p) {
            const cgltf_primitive& primitive = node.mesh->primitives[p];
            if (primitive.material == nullptr) {
                throw std::runtime_error("A primitive in " + path + " has no material");
            }
            std::size_t materialIndex = static_cast<std::size_t>(primitive.material - data->materials);

            // glTF requires min and max on POSITION, so the box comes from the accessor, not from every vertex.
            const cgltf_accessor* position = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
            if (!position->has_min || !position->has_max) {
                throw std::runtime_error("A POSITION accessor in " + path + " has no min or max");
            }
            glm::vec3 localMin = glm::make_vec3(position->min);
            glm::vec3 localMax = glm::make_vec3(position->max);

            // All 8 corners, because a rotated box's extremes can be any of its corners.
            glm::vec3 itemMin = glm::vec3(std::numeric_limits<float>::max());
            glm::vec3 itemMax = glm::vec3(-std::numeric_limits<float>::max());
            for (int corner = 0; corner < 8; ++corner) {
                glm::vec3 point = localMin;
                if ((corner & 1) != 0) {
                    point.x = localMax.x;
                }
                if ((corner & 2) != 0) {
                    point.y = localMax.y;
                }
                if ((corner & 4) != 0) {
                    point.z = localMax.z;
                }
                glm::vec3 worldPoint = glm::vec3(transform * glm::vec4(point, 1.0f));
                itemMin = glm::min(itemMin, worldPoint);
                itemMax = glm::max(itemMax, worldPoint);
            }
            boundsMin = glm::min(boundsMin, itemMin);
            boundsMax = glm::max(boundsMax, itemMax);

            glm::vec3 center = 0.5f * (itemMin + itemMax);
            glm::vec3 extents = 0.5f * (itemMax - itemMin);
            m_drawItems.push_back(DrawItem{loadMesh(primitive), transform, &m_materials[materialIndex], center, extents});
        }
    }

    m_boundsCenter = 0.5f * (boundsMin + boundsMax);
    m_boundsRadius = 0.5f * glm::length(boundsMax - boundsMin);
}

glm::vec3 Model::boundsCenter() const
{
    return m_boundsCenter;
}

float Model::boundsRadius() const
{
    return m_boundsRadius;
}

int Model::meshCount() const
{
    return static_cast<int>(m_drawItems.size());
}

int Model::draw(const Shader& shader, const Frustum* frustum) const
{
    shader.setInt("baseColorTexture", 0);
    shader.setInt("metallicRoughnessTexture", 1);
    shader.setInt("normalTexture", 2);
    shader.setInt("occlusionTexture", 3);
    shader.setInt("emissiveTexture", 4);

    int drawn = 0;
    for (const DrawItem& item : m_drawItems) {
        if (frustum != nullptr && !isBoxInFrustum(*frustum, item.boundsCenter, item.boundsExtents)) {
            continue;
        }

        const Material& material = *item.material;
        material.baseColor->bind(0);
        material.metallicRoughness->bind(1);
        material.normal->bind(2);
        material.occlusion->bind(3);
        material.emissive->bind(4);
        shader.setVec4("baseColorFactor", material.baseColorFactor);
        shader.setFloat("metallicFactor", material.metallicFactor);
        shader.setFloat("roughnessFactor", material.roughnessFactor);
        shader.setVec3("emissiveFactor", material.emissiveFactor);
        shader.setFloat("alphaCutoff", material.alphaCutoff);
        shader.setInt("doubleSided", static_cast<int>(material.doubleSided));
        shader.setMat4("model", item.transform);
        item.mesh->draw();
        ++drawn;
    }
    return drawn;
}
