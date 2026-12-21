#pragma once

#include <glad/glad.h>

#include <string>

class Texture {
public:
    explicit Texture(const std::string& path);
    // A 1 x 1 opaque texture, used when a material has no texture in a slot.
    Texture(unsigned char red, unsigned char green, unsigned char blue);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void bind(GLuint unit) const;

private:
    GLuint m_id = 0;
};
