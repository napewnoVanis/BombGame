#include "LightPoint.h"

#include <glm/gtc/matrix_transform.hpp>

LightPoint::LightPoint()
{
    light.position = glm::vec3(0.0f, 0.0f, 0.0f);
    light.color = glm::vec3(1.0f, 1.0f, 1.0f);
    light.power = 500.0f;

    enabled = true;
    debugModelLoaded = false;

    debugBlockSize = 0.6f;
    debugColor = glm::vec4(1.0f, 0.9f, 0.2f, 1.0f);
}

void LightPoint::loadDebugModel()
{
    debugModel.loadFromFile("assets/models/block.obj");

    debugModel.setColor(debugColor);

    debugModel.setLightingSettings(1.0f, 0.0f, 1.0f);

    debugModelLoaded = true;
}

void LightPoint::setPosition(glm::vec3 position)
{
    light.position = position;
}

void LightPoint::setColor(glm::vec3 color)
{
    light.color = color;
}

void LightPoint::setPower(float power)
{
    light.power = power;
}

void LightPoint::setEnabled(bool enabled)
{
    this->enabled = enabled;
}

void LightPoint::setDebugBlockSize(float size)
{
    debugBlockSize = size;
}

void LightPoint::setDebugColor(glm::vec4 color)
{
    debugColor = color;

    if (debugModelLoaded)
    {
        debugModel.setColor(debugColor);
    }
}

glm::vec3 LightPoint::getPosition() const
{
    return light.position;
}

glm::vec3 LightPoint::getColor() const
{
    return light.color;
}

float LightPoint::getPower() const
{
    return light.power;
}

bool LightPoint::isEnabled() const
{
    return enabled;
}

PointLight LightPoint::getPointLight() const
{
    return light;
}

void LightPoint::drawDebug(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    if (!debugModelLoaded)
    {
        return;
    }

    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, light.position - glm::vec3(0.0f, debugBlockSize * 0.5f, 0.0f));

    M = glm::scale(M, glm::vec3(debugBlockSize, debugBlockSize, debugBlockSize));

    debugModel.draw(shader, P, V, M, cameraPosition, lights);
}
