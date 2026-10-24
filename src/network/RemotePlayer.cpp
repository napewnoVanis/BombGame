#include "RemotePlayer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

RemotePlayer::RemotePlayer()
{
    feetPosition = glm::vec3(0.0f);
    velocity = glm::vec3(0.0f);
    rotationY = 0.0f;
    currentHeight = 1.8f;
    collisionRadius = 0.32f;
    scale = 1.05f;
    crouching = false;
    onGround = true;
    alive = true;
    loaded = false;
}

void RemotePlayer::load(const std::string& teamTexturePath)
{
    model.load(teamTexturePath);
    loaded = true;
}

void RemotePlayer::reset(glm::vec3 feetPosition)
{
    this->feetPosition = feetPosition;
    velocity = glm::vec3(0.0f);
    rotationY = 0.0f;
    currentHeight = 1.8f;
    collisionRadius = 0.32f;
    crouching = false;
    onGround = true;
    alive = true;
    model.setAnimationState(PlayerAnimationState::Idle);
}

void RemotePlayer::update(float deltaTime)
{
    if (!alive)
    {
        return;
    }

    model.update(deltaTime);
}

void RemotePlayer::setState(glm::vec3 headPosition, glm::vec3 velocity, float rotationY, float height, float radius, bool crouching, bool onGround, bool alive)
{
    this->currentHeight = height;
    this->collisionRadius = radius;
    this->feetPosition = headPosition - glm::vec3(0.0f, height, 0.0f);
    this->velocity = velocity;
    this->rotationY = rotationY;
    this->crouching = crouching;
    this->onGround = onGround;
    this->alive = alive;

    updateAnimation();
}

void RemotePlayer::updateAnimation()
{
    if (!alive)
    {
        model.setAnimationState(PlayerAnimationState::Idle);
        return;
    }

    bool moving = glm::length(glm::vec2(velocity.x, velocity.z)) > 0.15f;

    if (!onGround)
    {
        model.setAnimationState(PlayerAnimationState::Jump);
        return;
    }

    if (crouching)
    {
        if (moving)
        {
            model.setAnimationState(PlayerAnimationState::CrouchWalk);
        }
        else
        {
            model.setAnimationState(PlayerAnimationState::Crouch);
        }

        return;
    }

    if (moving)
    {
        model.setAnimationState(PlayerAnimationState::Run);
    }
    else
    {
        model.setAnimationState(PlayerAnimationState::Idle);
    }
}

glm::vec3 RemotePlayer::getFeetPosition() const
{
    return feetPosition;
}

glm::vec3 RemotePlayer::getHeadPosition() const
{
    return feetPosition + glm::vec3(0.0f, currentHeight, 0.0f);
}

glm::vec3 RemotePlayer::getVelocity() const
{
    return velocity;
}

glm::vec3 RemotePlayer::getForwardVector() const
{
    float radians = glm::radians(rotationY);
    return glm::normalize(glm::vec3(std::sin(radians), 0.0f, std::cos(radians)));
}

float RemotePlayer::getRotationY() const
{
    return rotationY;
}

float RemotePlayer::getCurrentHeight() const
{
    return currentHeight;
}

float RemotePlayer::getCollisionRadius() const
{
    return collisionRadius;
}

bool RemotePlayer::getIsCrouching() const
{
    return crouching;
}

bool RemotePlayer::getOnGround() const
{
    return onGround;
}

bool RemotePlayer::isAlive() const
{
    return alive;
}

glm::vec3 RemotePlayer::getHeldBombPosition() const
{
    glm::vec3 forward = getForwardVector();
    glm::vec3 right = glm::normalize(glm::vec3(forward.z, 0.0f, -forward.x));
    return feetPosition + glm::vec3(0.0f, currentHeight * 0.72f, 0.0f) + forward * 0.43f + right * 0.22f;
}

void RemotePlayer::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    if (!loaded || !alive)
    {
        return;
    }

    model.draw(shader, P, V, feetPosition, rotationY, scale, cameraPosition, lights);
}
