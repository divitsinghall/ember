#pragma once

#include <glad/glad.h>

enum class FramebufferKind {
    HdrColor,
    DepthOnly,
};

class Framebuffer {
public:
    Framebuffer(int width, int height, FramebufferKind kind);
    ~Framebuffer();
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void bind() const;
    void bindColorTexture(GLuint unit) const;
    void bindDepthTexture(GLuint unit) const;

private:
    GLuint m_fbo = 0;
    GLuint m_colorTexture = 0;
    GLuint m_depthTexture = 0;
};
