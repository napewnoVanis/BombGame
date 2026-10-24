#ifndef BOMBGAME_LIGHTTOWER_H
#define BOMBGAME_LIGHTTOWER_H

#include <glm/glm.hpp>
#include <vector>

#include "../graphics/Model.h"
#include "../graphics/MainShader.h"
#include "LightPoint.h"

class LightTower {
public:
    LightTower();

    void load();

    void setPosition(glm::vec3 position);
    void setRotationY(float rotationY);
    void setScale(float scale);

    void setLightColor(glm::vec3 color);
    void setLightPower(float power);
    void setLightOffset(glm::vec3 offset);
    void setLightEnabled(bool enabled);

    glm::vec3 getPosition() const;
    PointLight getLight() const;
    bool isLightEnabled() const;

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

    void drawDebugLight(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    Model model;
    LightPoint light;

    glm::vec3 position;
    glm::vec3 lightOffset;
    glm::vec3 localCenter;

    float rotationY;
    float scale;

    glm::mat4 getModelMatrix() const;
    void updateLightPosition();
};

#endif
