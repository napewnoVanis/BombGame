#ifndef BOMBGAME_SKYBOX_H
#define BOMBGAME_SKYBOX_H

#include <glm/glm.hpp>
#include <vector>

#include "Model.h"
#include "MainShader.h"

class SkyBox {
public:
    SkyBox();

    void load();

    void setScale(float scale);
    void setRotationY(float rotationY);

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition);

private:
    Model model;

    float scale;
    float rotationY;
};

#endif
