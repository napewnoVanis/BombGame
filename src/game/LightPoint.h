#ifndef BOMBGAME_LIGHTPOINT_H
#define BOMBGAME_LIGHTPOINT_H

#include <glm/glm.hpp>
#include <vector>

#include "../graphics/MainShader.h"
#include "../graphics/Model.h"

class LightPoint {
public:
    LightPoint();

    void loadDebugModel();

    void setPosition(glm::vec3 position);
    void setColor(glm::vec3 color);
    void setPower(float power);
    void setEnabled(bool enabled);

    void setDebugBlockSize(float size);
    void setDebugColor(glm::vec4 color);

    glm::vec3 getPosition() const;
    glm::vec3 getColor() const;
    float getPower() const;
    bool isEnabled() const;

    PointLight getPointLight() const;

    void drawDebug(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    PointLight light;

    Model debugModel;

    bool enabled;
    bool debugModelLoaded;

    float debugBlockSize;
    glm::vec4 debugColor;
};

#endif
