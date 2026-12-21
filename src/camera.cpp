#include "camera.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

static const glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
static const float moveSpeed = 3.0f;
static const float mouseSensitivity = 0.1f;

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
    return glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);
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
