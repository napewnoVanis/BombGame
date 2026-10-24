#include "Player.h"

#include "CollisionSystem.h"
#include "../core/Input.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <algorithm>

Player::Player()
{
    position = glm::vec3(0.0f, 1.8f, 5.0f);
    velocity = glm::vec3(0.0f);

    currentMoveDirection = glm::vec3(0.0f);
    currentMoveSpeed = 0.0f;

    onGround = true;
    isCrouching = false;

    debugMode = false;
    debugModeWasDown = false;

    mouseSensitivity = 0.08f;

    standingHeight = 1.8f;
    crouchHeight = 1.1f;
    currentHeight = standingHeight;

    collisionRadius = 0.32f;

    jumpStrength = 7.0f;
    gravity = 18.0f;


    startMoveSpeed = 4.5f;
    maxMoveSpeed = 15.0f;
    crouchMaxMoveSpeed = 3.0f;
    moveAcceleration = 2.5f;


    turnPenaltyStartDot = 0.65f;
    turnPenaltyStrength = 0.55f;

    debugFlySpeed = 10.0f;
    debugFlyFastMultiplier = 3.0f;

    camera.setPosition(position);
}

void Player::Update(float deltaTime, const CollisionSystem& collisionSystem)
{
    camera.addRotation(Input::getMouseDeltaX() * mouseSensitivity, Input::getMouseDeltaY() * mouseSensitivity);

    bool debugModeDown = Input::isKeyDown(GLFW_KEY_F3);
    bool debugModePressed = debugModeDown && !debugModeWasDown;

    if (debugModePressed)
    {
        debugMode = !debugMode;

        velocity = glm::vec3(0.0f);
        currentMoveDirection = glm::vec3(0.0f);
        currentMoveSpeed = 0.0f;

        isCrouching = false;
        currentHeight = standingHeight;
    }

    debugModeWasDown = debugModeDown;

    if (debugMode)
    {
        updateDebugMode(deltaTime);
    }
    else
    {
        updateNormalMode(deltaTime, collisionSystem);
    }

    camera.setPosition(position);
}

void Player::setPosition(glm::vec3 position)
{
    this->position = position;

    velocity = glm::vec3(0.0f);
    currentMoveDirection = glm::vec3(0.0f);
    currentMoveSpeed = 0.0f;

    currentHeight = standingHeight;
    isCrouching = false;
    onGround = true;

    camera.setPosition(position);
}

void Player::resetView()
{
    camera.setRotation(45.0f, -12.0f);
}

void Player::updateDebugMode(float deltaTime)
{
    glm::vec3 direction = glm::vec3(0.0f);

    if (Input::isKeyDown(GLFW_KEY_W))
    {
        direction += camera.getFront();
    }

    if (Input::isKeyDown(GLFW_KEY_S))
    {
        direction -= camera.getFront();
    }

    if (Input::isKeyDown(GLFW_KEY_D))
    {
        direction += camera.getRight();
    }

    if (Input::isKeyDown(GLFW_KEY_A))
    {
        direction -= camera.getRight();
    }

    if (Input::isKeyDown(GLFW_KEY_SPACE))
    {
        direction += glm::vec3(0.0f, 1.0f, 0.0f);
    }

    if (Input::isKeyDown(GLFW_KEY_LEFT_SHIFT))
    {
        direction -= glm::vec3(0.0f, 1.0f, 0.0f);
    }

    if (glm::length(direction) > 0.0f)
    {
        direction = glm::normalize(direction);
    }

    float currentDebugSpeed = debugFlySpeed;

    if (Input::isKeyDown(GLFW_KEY_LEFT_ALT))
    {
        currentDebugSpeed *= debugFlyFastMultiplier;
    }

    position += direction * currentDebugSpeed * deltaTime;

    velocity = glm::vec3(0.0f);
    currentMoveDirection = glm::vec3(0.0f);
    currentMoveSpeed = 0.0f;
}

void Player::updateCrouchState(const CollisionSystem& collisionSystem, bool crouchDown)
{
    float feetY = position.y - currentHeight;

    if (crouchDown)
    {
        currentHeight = crouchHeight;
        position.y = feetY + currentHeight;
        isCrouching = true;

        return;
    }

    if (!isCrouching)
    {
        currentHeight = standingHeight;
        position.y = feetY + currentHeight;
        return;
    }

    glm::vec3 standPosition = position;
    standPosition.y = feetY + standingHeight;

    bool canStand = !collisionSystem.isPlayerColliding(standPosition, standingHeight, collisionRadius);

    if (canStand)
    {
        currentHeight = standingHeight;
        position = standPosition;
        isCrouching = false;
    }
    else
    {
        currentHeight = crouchHeight;
        position.y = feetY + currentHeight;
        isCrouching = true;
    }
}

void Player::updateMoveSpeedAndDirection(glm::vec3 inputDirection, float deltaTime)
{
    bool hasInput = glm::length(inputDirection) > 0.0001f;

    if (!hasInput)
    {


        currentMoveDirection = glm::vec3(0.0f);
        currentMoveSpeed = 0.0f;
        return;
    }

    inputDirection = glm::normalize(inputDirection);

    float maxAllowedSpeed = isCrouching ? crouchMaxMoveSpeed : maxMoveSpeed;

    if (currentMoveSpeed <= 0.0001f)
    {


        currentMoveSpeed = isCrouching ? crouchMaxMoveSpeed : startMoveSpeed;
        currentMoveDirection = inputDirection;
        return;
    }


    float turnDot = glm::dot(currentMoveDirection, inputDirection);

    if (turnDot < turnPenaltyStartDot)
    {
        float turnSeverity = (turnPenaltyStartDot - turnDot) / (turnPenaltyStartDot + 1.0f);
        turnSeverity = std::clamp(turnSeverity, 0.0f, 1.0f);

        float speedMultiplier = 1.0f - turnSeverity * turnPenaltyStrength;
        speedMultiplier = std::clamp(speedMultiplier, 0.25f, 1.0f);

        currentMoveSpeed *= speedMultiplier;

        if (currentMoveSpeed < startMoveSpeed)
        {
            currentMoveSpeed = startMoveSpeed;
        }
    }


    currentMoveDirection = inputDirection;


    currentMoveSpeed += moveAcceleration * deltaTime;

    if (currentMoveSpeed > maxAllowedSpeed)
    {
        currentMoveSpeed = maxAllowedSpeed;
    }

    if (isCrouching && currentMoveSpeed > crouchMaxMoveSpeed)
    {
        currentMoveSpeed = crouchMaxMoveSpeed;
    }
}

void Player::updateNormalMode(float deltaTime, const CollisionSystem& collisionSystem)
{
    glm::vec3 inputDirection = glm::vec3(0.0f);

    if (Input::isKeyDown(GLFW_KEY_W))
    {
        inputDirection += camera.getMoveForward();
    }

    if (Input::isKeyDown(GLFW_KEY_S))
    {
        inputDirection -= camera.getMoveForward();
    }

    if (Input::isKeyDown(GLFW_KEY_D))
    {
        inputDirection += camera.getRight();
    }

    if (Input::isKeyDown(GLFW_KEY_A))
    {
        inputDirection -= camera.getRight();
    }

    if (glm::length(inputDirection) > 0.0f)
    {
        inputDirection = glm::normalize(inputDirection);
    }

    bool crouchDown =
        Input::isKeyDown(GLFW_KEY_LEFT_CONTROL) ||
        Input::isKeyDown(GLFW_KEY_C);

    updateCrouchState(collisionSystem, crouchDown);

    updateMoveSpeedAndDirection(inputDirection, deltaTime);

    velocity.x = currentMoveDirection.x * currentMoveSpeed;
    velocity.z = currentMoveDirection.z * currentMoveSpeed;

    if (Input::isKeyDown(GLFW_KEY_SPACE) && onGround && !isCrouching)
    {
        velocity.y = jumpStrength;
        onGround = false;
    }

    velocity.y -= gravity * deltaTime;

    bool wasMovingDown = velocity.y <= 0.0f;

    CollisionMoveResult moveResult = collisionSystem.movePlayer(position, velocity, deltaTime, currentHeight, collisionRadius);

    position = moveResult.position;
    onGround = moveResult.onGround;


    if (moveResult.hitX || moveResult.hitZ)
    {
        currentMoveDirection = glm::vec3(0.0f);
        currentMoveSpeed = 0.0f;

        velocity.x = 0.0f;
        velocity.z = 0.0f;
    }

    if (moveResult.hitY)
    {
        velocity.y = 0.0f;
    }

    if (onGround && wasMovingDown)
    {
        velocity.y = 0.0f;
    }
}

glm::vec3 Player::getPosition() const
{
    return position;
}

glm::vec3 Player::getVelocity() const
{
    return velocity;
}

float Player::getCurrentHeight() const
{
    return currentHeight;
}

float Player::getStandingHeight() const
{
    return standingHeight;
}

float Player::getCrouchHeight() const
{
    return crouchHeight;
}

float Player::getCollisionRadius() const
{
    return collisionRadius;
}

bool Player::getDebugMode() const
{
    return debugMode;
}

bool Player::getIsCrouching() const
{
    return isCrouching;
}

bool Player::getOnGround() const
{
    return onGround;
}

Camera& Player::getCamera()
{
    return camera;
}
