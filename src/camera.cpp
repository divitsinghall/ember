#include "camera.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

static const glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
static const float moveSpeed = 3.0f;
static const float mouseSensitivity = 0.1f;
static const float fovYDegrees = 60.0f;
static const float nearPlane = 0.1f;
static const float farPlane = 100.0f;

static Plane makePlane(glm::vec3 point, glm::vec3 normal)
{
    glm::vec3 unitNormal = glm::normalize(normal);
    return Plane{unitNormal, glm::dot(unitNormal, point)};
}

bool isBoxInFrustum(const Frustum& frustum, glm::vec3 center, glm::vec3 extents)
{
    for (const Plane& plane : frustum.planes) {
        // Half the box's thickness measured along the plane normal.
        float radius = extents.x * std::abs(plane.normal.x) + extents.y * std::abs(plane.normal.y) +
                       extents.z * std::abs(plane.normal.z);
        float centerDistance = glm::dot(plane.normal, center) - plane.distance;
        if (centerDistance < -radius) {
            return false;
        }
    }
    return true;
}

Camera::Camera(glm::vec3 position, float yaw, float pitch)
    : m_position(position)
    , m_yaw(yaw)
    , m_pitch(pitch)
{
}

void Camera::update(GLFWwindow* window, float deltaTime)
{
    glm::vec3 forward = front();
    glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));
    float step = moveSpeed * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        m_position += forward * step;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        m_position -= forward * step;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        m_position += right * step;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        m_position -= right * step;
    }

    double cursorX = 0.0;
    double cursorY = 0.0;
    glfwGetCursorPos(window, &cursorX, &cursorY);

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) != GLFW_PRESS) {
        m_looking = false;
        return;
    }

    // Skip the first frame of a drag so the cursor jump since the last drag does not spin the view.
    if (m_looking) {
        m_yaw += static_cast<float>(cursorX - m_lastCursorX) * mouseSensitivity;
        m_pitch -= static_cast<float>(cursorY - m_lastCursorY) * mouseSensitivity;
        m_pitch = glm::clamp(m_pitch, -89.0f, 89.0f);
    }
    m_lastCursorX = cursorX;
    m_lastCursorY = cursorY;
    m_looking = true;
}

glm::mat4 Camera::viewMatrix() const
{
    return glm::lookAt(m_position, m_position + front(), worldUp);
}

glm::mat4 Camera::projectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(fovYDegrees), aspect, nearPlane, farPlane);
}

// LearnOpenGL "Frustum Culling": the side planes pass through the camera and each contains one
// edge of the far rectangle, so their normals come from cross products with that edge.
Frustum Camera::frustum(float aspect) const
{
    glm::vec3 forward = front();
    glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));
    glm::vec3 up = glm::cross(right, forward);
    float halfHeight = farPlane * std::tan(glm::radians(fovYDegrees) * 0.5f);
    float halfWidth = halfHeight * aspect;
    glm::vec3 toFar = farPlane * forward;

    Frustum result;
    result.planes[0] = makePlane(m_position + nearPlane * forward, forward);
    result.planes[1] = makePlane(m_position + toFar, -forward);
    result.planes[2] = makePlane(m_position, glm::cross(toFar - right * halfWidth, up));
    result.planes[3] = makePlane(m_position, glm::cross(up, toFar + right * halfWidth));
    result.planes[4] = makePlane(m_position, glm::cross(right, toFar - up * halfHeight));
    result.planes[5] = makePlane(m_position, glm::cross(toFar + up * halfHeight, right));
    return result;
}

glm::vec3 Camera::position() const
{
    return m_position;
}

glm::vec3 Camera::front() const
{
    float yaw = glm::radians(m_yaw);
    float pitch = glm::radians(m_pitch);
    glm::vec3 direction;
    direction.x = std::cos(yaw) * std::cos(pitch);
    direction.y = std::sin(pitch);
    direction.z = std::sin(yaw) * std::cos(pitch);
    return glm::normalize(direction);
}
