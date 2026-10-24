#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>

Camera::Camera()
{
    position = glm::vec3(0.0f, 1.8f, 5.0f);
    x = -90.0f;
    y = 0.0f;
}
void Camera::setPosition(glm::vec3 position)
{
    this->position = position;
}
void Camera::addRotation(float OffsetX, float OffsetY)
{
    x += OffsetX;
    y += OffsetY;

    if (y > 89.0f) y = 89.0f;
    if (y < -89.0f) y = -89.0f;
}
void Camera::setRotation(float x, float y)
{
    this->x = x;
    this->y = y;

    if (this->y > 89.0f)
    {
        this->y = 89.0f;
    }

    if (this->y < -89.0f)
    {
        this->y = -89.0f;
    }
}
glm::vec3 Camera::getPosition()
{
    return position;
}

glm::vec3 Camera::getFront()
{
    glm::vec3 front;

    front.x = cos(glm::radians(x)) * cos(glm::radians(y));
    front.y = sin(glm::radians(y));
    front.z = sin(glm::radians(x)) * cos(glm::radians(y));

    return glm::normalize(front);
}

glm::vec3 Camera::getMoveForward()
{
    glm::vec3 front = getFront();
    front.y = 0.0f;

    if (glm::length(front) == 0.0f) return glm::vec3(0.0f, 0.0f, -1.0f);

    return glm::normalize(front);
}

glm::vec3 Camera::getRight()
{
    return glm::normalize(glm::cross(getMoveForward(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::mat4 Camera::getViewMatrix()
{
    return glm::lookAt(position, position + getFront(), glm::vec3(0.0f, 1.0f, 0.0f));
}
