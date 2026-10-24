#ifndef BOMBGAME_BOT_H
#define BOMBGAME_BOT_H

#include <glm/glm.hpp>
#include <vector>
#include <string>

#include "PlayerModel.h"
#include "CollisionSystem.h"
#include "../graphics/MainShader.h"

class Arena;
class BombManager;
class CollisionSystem;
class Player;

enum class BotAIState {
    Idle,
    SearchingBomb,
    MovingToBomb,
    HoldingBomb,
    DodgingPlayerBomb,
    EscapingExplosion
};

class Bot {
public:
    Bot();

    void load();
    void reset(glm::vec3 position, glm::vec3 lookTarget);
    void update(float deltaTime);
    void updateAI(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player, const Arena& arena);

    void setPosition(glm::vec3 position);
    void setRotationY(float rotationY);
    void lookAt(glm::vec3 target);

    void setAnimationState(PlayerAnimationState state);
    PlayerAnimationState getAnimationState() const;
    std::string getAnimationStateName() const;
    std::string getAIStateName() const;

    glm::vec3 getPosition() const;
    float getCurrentHeight() const;
    float getCollisionRadius() const;
    bool isAlive() const;
    void destroy();

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    PlayerModel model;

    BotAIState aiState;

    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 dangerPosition;
    glm::vec3 targetPosition;
    glm::vec3 dodgeDirection;
    glm::vec3 lastMoveDirection;
    glm::vec3 currentMoveDirection;

    float rotationY;
    float scale;

    float standingHeight;
    float crouchHeight;
    float currentHeight;
    float collisionRadius;

    float verticalVelocity;
    float gravity;
    float jumpStrength;
    float moveSpeed;
    float dodgeSpeed;
    float crouchMoveSpeed;
    float currentMoveSpeed;
    float startMoveSpeed;
    float maxMoveSpeed;
    float crouchMaxMoveSpeed;
    float moveAcceleration;
    float turnPenaltyStartDot;
    float turnPenaltyStrength;
    float pickupRange;
    float pickupVerticalRange;
    float approachPlayerDistance;
    float throwDecisionTimer;
    float dodgeTimer;
    float dodgeCrouchTimer;
    float dodgeCrouchCooldown;
    float escapeTimer;
    float stuckTimer;

    bool onGround;
    bool isCrouching;
    bool alive;

    void updateDecision(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player, const Arena& arena);
    void updateHoldingBomb(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player);
    void updateDodging(float deltaTime, const CollisionSystem& collisionSystem, Player& player);
    void updateEscaping(float deltaTime, const CollisionSystem& collisionSystem);
    void updateSearching(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager);
    void updateIdle(float deltaTime, const CollisionSystem& collisionSystem, Player& player);

    void moveBot(glm::vec3 direction, float speed, float deltaTime, const CollisionSystem& collisionSystem, bool forceCrouch);
    void updateMoveSpeedAndDirection(glm::vec3 inputDirection, float desiredMaxSpeed, float deltaTime);
    CollisionMoveResult testMove(glm::vec3 direction, float speed, float deltaTime, const CollisionSystem& collisionSystem, float height) const;
    bool canStand(const CollisionSystem& collisionSystem) const;
    void updateAnimation();
    void chooseDodgeDirection(const CollisionSystem& collisionSystem, Player& player);
    bool canMoveInDirection(glm::vec3 direction, float distance, const CollisionSystem& collisionSystem, float height) const;
    float getMoveClearance(glm::vec3 direction, const CollisionSystem& collisionSystem, float height) const;
    glm::vec3 findSafeMoveDirection(glm::vec3 preferredDirection, const CollisionSystem& collisionSystem, float height) const;
    bool canJumpOneBlock(glm::vec3 direction, const CollisionSystem& collisionSystem) const;
    void throwBombAtPlayer(BombManager& bombManager, Player& player);

    glm::vec3 getForwardVector() const;
    glm::vec3 getRightVector() const;
    glm::vec3 getHeldBombPosition() const;
    glm::vec3 getPlayerFeetPosition(Player& player) const;
    glm::vec3 getHorizontalDirectionTo(glm::vec3 target) const;

    float horizontalDistance(glm::vec3 a, glm::vec3 b) const;
    float randomFloat(float min, float max) const;
    int randomInt(int min, int max) const;
    bool randomBool() const;
};

#endif
