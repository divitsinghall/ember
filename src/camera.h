#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;

// Points p on the plane satisfy dot(normal, p) == distance; normal has unit length.
struct Plane {
    glm::vec3 normal;
    float distance;
};

// Six planes whose normals all point into the view volume.
struct Frustum {
    Plane planes[6];
};

// True unless the axis-aligned box lies entirely behind one of the planes. A box outside the
// frustum near a corner can still pass, which only means it is drawn when it need not be.
bool isBoxInFrustum(const Frustum& frustum, glm::vec3 center, glm::vec3 extents);

class Camera {
public:
    Camera() = default;
    // Yaw and pitch in degrees; yaw 0 looks along +X and turns toward +Z.
    Camera(glm::vec3 position, float yaw, float pitch);

    void update(GLFWwindow* window, float deltaTime);
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;
    // The same view volume as viewMatrix and projectionMatrix, in world space.
    Frustum frustum(float aspect) const;
    glm::vec3 position() const;

private:
    glm::vec3 front() const;

    glm::vec3 m_position = glm::vec3(0.0f, 0.0f, 3.0f);
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    double m_lastCursorX = 0.0;
    double m_lastCursorY = 0.0;
    bool m_looking = false;
};
