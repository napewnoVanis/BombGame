#include "LightTower.h"

#include <glm/gtc/matrix_transform.hpp>

LightTower::LightTower()
{
    position = glm::vec3(0.0f, 0.0f, 0.0f);
    rotationY = 0.0f;
    scale = 0.02f;

    localCenter = glm::vec3(-102.8f, -1.0f, -102.8f);

    lightOffset = glm::vec3(0.0f, 9.0f, 0.0f);

    light.setPosition(position + lightOffset);
    light.setColor(glm::vec3(1.0f, 0.92f, 0.75f));
    light.setPower(650.0f);
    light.setEnabled(true);

    light.setDebugBlockSize(0.7f);
    light.setDebugColor(glm::vec4(1.0f, 0.9f, 0.15f, 1.0f));
}

void LightTower::load()
{
    model.loadFromFile("assets/models/Light2.obj");

    model.setDiffuseTexture("assets/light-tower/textures/Light_initialShadingGroup_BaseColor.png");

    model.setNormalTexture("assets/light-tower/textures/Light_initialShadingGroup_Normal.png");

    model.setRoughnessTexture("assets/light-tower/textures/Light_initialShadingGroup_Roughness.png");

    model.setEmissionTexture("assets/light-tower/textures/Light_initialShadingGroup_Emissive.png");

    model.setColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    model.setLightingSettings(0.10f, 0.25f, 48.0f);

    model.setEmissionStrength(0.4f);

    light.loadDebugModel();
}

void LightTower::setPosition(glm::vec3 position)
{
    this->position = position;
    updateLightPosition();
}

void LightTower::setRotationY(float rotationY)
{
    this->rotationY = rotationY;
}

void LightTower::setScale(float scale)
{
    this->scale = scale;
}

void LightTower::setLightColor(glm::vec3 color)
{
    light.setColor(color);
}

void LightTower::setLightPower(float power)
{
    light.setPower(power);
}

void LightTower::setLightOffset(glm::vec3 offset)
{
    lightOffset = offset;
    updateLightPosition();
}

void LightTower::setLightEnabled(bool enabled)
{
    light.setEnabled(enabled);
}

glm::vec3 LightTower::getPosition() const
{
    return position;
}

PointLight LightTower::getLight() const
{
    return light.getPointLight();
}

bool LightTower::isLightEnabled() const
{
    return light.isEnabled();
}

void LightTower::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    model.draw(shader, P, V, getModelMatrix(), cameraPosition, lights);
}

void LightTower::drawDebugLight(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    light.drawDebug(shader, P, V, cameraPosition, lights);
}

glm::mat4 LightTower::getModelMatrix() const
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, position);
    M = glm::rotate(M, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::scale(M, glm::vec3(scale, scale, scale));
    M = glm::translate(M, -localCenter);

    return M;
}

void LightTower::updateLightPosition()
{
    light.setPosition(position + lightOffset);
}
