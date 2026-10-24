#include "SkyBox.h"

#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>

SkyBox::SkyBox()
{
    scale = 180.0f;
    rotationY = 0.0f;
}

void SkyBox::load()
{
    model.loadFromFile("assets/models/sphere.obj");

    model.setDiffuseTexture("assets/textures/sky2.png");

    model.setColor(glm::vec4(1.0f));

    model.setLightingSettings(1.0f, 0.0f, 1.0f);

    model.setHeightSettings(0.0f, 1);

    model.setUvRandomRotation(false);
}

void SkyBox::setScale(float scale)
{
    this->scale = scale;
}

void SkyBox::setRotationY(float rotationY)
{
    this->rotationY = rotationY;
}

void SkyBox::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition)
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, cameraPosition);

    M = glm::rotate(M, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));

    M = glm::scale(M, glm::vec3(scale));

    std::vector<PointLight> emptyLights;

    glDepthMask(GL_FALSE);

    model.draw(shader, P, V, M, cameraPosition, emptyLights);

    glDepthMask(GL_TRUE);
}
