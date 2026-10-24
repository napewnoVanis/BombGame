#ifndef BOMBGAME_REMOTEPLAYER_H
#define BOMBGAME_REMOTEPLAYER_H

#include <glm/glm.hpp>
#include <vector>
#include <string>

#include "../game/PlayerModel.h"
#include "../graphics/MainShader.h"

class RemotePlayer {
public:
    RemotePlayer();

    void load(const std::string& teamTexturePath);
    void reset(glm::vec3 feetPosition);
    void update(float deltaTime);
    void setState(glm::vec3 headPosition, glm::vec3 velocity, float rotationY, float height, float radius, bool crouching, bool onGround, bool alive);

    glm::vec3 getFeetPosition() const;
    glm::vec3 getHeadPosition() const;
    glm::vec3 getVelocity() const;
    glm::vec3 getForwardVector() const;
    float getRotationY() const;
    float getCurrentHeight() const;
    float getCollisionRadius() const;
    bool getIsCrouching() const;
    bool getOnGround() const;
    bool isAlive() const;
    glm::vec3 getHeldBombPosition() const;

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    PlayerModel model;

    glm::vec3 feetPosition;
    glm::vec3 velocity;
    float rotationY;
    float currentHeight;
    float collisionRadius;
    float scale;
    bool crouching;
    bool onGround;
    bool alive;
    bool loaded;

    void updateAnimation();
};

#endif
