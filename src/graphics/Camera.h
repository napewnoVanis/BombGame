#ifndef BOMBGAME_CAMERA_H
#define BOMBGAME_CAMERA_H


#include <glm/glm.hpp>

class Camera {
public:
    Camera();

    void setPosition(glm::vec3 position);
    void addRotation(float OffsetX, float OffsetY);
    void setRotation(float x, float y);

    glm::vec3 getPosition();
    glm::vec3 getFront();
    glm::vec3 getMoveForward();
    glm::vec3 getRight();
    glm::mat4 getViewMatrix();

private:
    glm::vec3 position;

    float x;
    float y;
};


#endif
