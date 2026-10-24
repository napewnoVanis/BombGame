#ifndef BOMBGAME_PLAYER_H
#define BOMBGAME_PLAYER_H

#include <glm/glm.hpp>

#include "../graphics/Camera.h"

class CollisionSystem;

class Player {
public:
    Player();

    void Update(float deltaTime, const CollisionSystem& collisionSystem);

    void setPosition(glm::vec3 position);
    void resetView();

    glm::vec3 getPosition() const;
    glm::vec3 getVelocity() const;

    float getCurrentHeight() const;
    float getStandingHeight() const;
    float getCrouchHeight() const;
    float getCollisionRadius() const;

    bool getDebugMode() const;
    bool getIsCrouching() const;
    bool getOnGround() const;

    Camera& getCamera();

private:
    glm::vec3 position;
    glm::vec3 velocity;


    glm::vec3 currentMoveDirection;
    float currentMoveSpeed;

    Camera camera;

    bool onGround;
    bool isCrouching;

    bool debugMode;
    bool debugModeWasDown;

    float mouseSensitivity;

    float standingHeight;
    float crouchHeight;
    float currentHeight;
    float collisionRadius;

    float jumpStrength;
    float gravity;


    float startMoveSpeed;
    float maxMoveSpeed;
    float crouchMaxMoveSpeed;
    float moveAcceleration;


    float turnPenaltyStartDot;
    float turnPenaltyStrength;

    float debugFlySpeed;
    float debugFlyFastMultiplier;

    void updateDebugMode(float deltaTime);
    void updateNormalMode(float deltaTime, const CollisionSystem& collisionSystem);

    void updateCrouchState(const CollisionSystem& collisionSystem, bool crouchDown);

    void updateMoveSpeedAndDirection(glm::vec3 inputDirection, float deltaTime);
};

#endif
