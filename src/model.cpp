#include "model.h"

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>

#include <cstdint>
#include <stdexcept>

static std::unique_ptr<Mesh> loadMesh(const cgltf_primitive& primitive)
{
    const cgltf_accessor* position = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
    const cgltf_accessor* normal = cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
    const cgltf_accessor* uv = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0);
    if (primitive.type != cgltf_primitive_type_triangles || primitive.indices == nullptr
        || position == nullptr || normal == nullptr || uv == nullptr) {
        throw std::runtime_error("Each primitive needs indexed triangles with POSITION, NORMAL and TEXCOORD_0");
    }

    std::vector<Vertex> vertices(position->count);
    for (cgltf_size i = 0; i < position->count; ++i) {
        cgltf_accessor_read_float(position, i, glm::value_ptr(vertices[i].position), 3);
        cgltf_accessor_read_float(normal, i, glm::value_ptr(vertices[i].normal), 3);
        cgltf_accessor_read_float(uv, i, glm::value_ptr(vertices[i].uv), 2);
    }

    std::vector<std::uint32_t> indices(primitive.indices->count);
    for (cgltf_size i = 0; i < primitive.indices->count; ++i) {
        indices[i] = static_cast<std::uint32_t>(cgltf_accessor_read_index(primitive.indices, i));
    }

    return std::make_unique<Mesh>(vertices, indices);
}

Model::Model(const std::string& path)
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

    std::string folder = path.substr(0, path.find_last_of('/') + 1);
    m_textures.resize(data->images_count);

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
            if (primitive.material == nullptr
                || primitive.material->pbr_metallic_roughness.base_color_texture.texture == nullptr) {
                throw std::runtime_error("A primitive in " + path + " has no base color texture");
            }

            const cgltf_image* image = primitive.material->pbr_metallic_roughness.base_color_texture.texture->image;
            if (image == nullptr || image->uri == nullptr) {
                throw std::runtime_error("Base color images in " + path + " must be external files");
            }

            std::size_t imageIndex = static_cast<std::size_t>(image - data->images);
            if (m_textures[imageIndex] == nullptr) {
                m_textures[imageIndex] = std::make_unique<Texture>(folder + image->uri);
            }

            m_drawItems.push_back(DrawItem{loadMesh(primitive), transform, m_textures[imageIndex].get()});
        }
    }
}

void Model::draw(const Shader& shader) const
{
    shader.setInt("baseColorTexture", 0);
    for (const DrawItem& item : m_drawItems) {
        shader.setMat4("model", item.transform);
        item.baseColor->bind(0);
        item.mesh->draw();
    }
}
