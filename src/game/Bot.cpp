#include "Bot.h"

#include "Arena.h"
#include "BombManager.h"
#include "CollisionSystem.h"
#include "Player.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

Bot::Bot()
{
    aiState = BotAIState::Idle;

    position = glm::vec3(0.0f, 0.0f, 0.0f);
    velocity = glm::vec3(0.0f);
    dangerPosition = glm::vec3(0.0f);
    targetPosition = glm::vec3(0.0f);
    dodgeDirection = glm::vec3(0.0f);
    lastMoveDirection = glm::vec3(0.0f);
    currentMoveDirection = glm::vec3(0.0f);

    rotationY = 0.0f;
    scale = 1.05f;

    standingHeight = 1.8f;
    crouchHeight = 1.1f;
    currentHeight = standingHeight;
    collisionRadius = 0.32f;

    verticalVelocity = 0.0f;
    gravity = 18.0f;
    jumpStrength = 7.0f;
    moveSpeed = 15.0f;
    dodgeSpeed = 7.0f;
    crouchMoveSpeed = 3.0f;
    currentMoveSpeed = 0.0f;
    startMoveSpeed = 4.5f;
    maxMoveSpeed = 15.0f;
    crouchMaxMoveSpeed = 3.0f;
    moveAcceleration = 2.5f;
    turnPenaltyStartDot = 0.65f;
    turnPenaltyStrength = 0.55f;
    pickupRange = 2.2f;
    pickupVerticalRange = 2.4f;
    approachPlayerDistance = 20.0f;
    throwDecisionTimer = 0.0f;
    dodgeTimer = 0.0f;
    dodgeCrouchTimer = 0.0f;
    dodgeCrouchCooldown = 0.0f;
    escapeTimer = 0.0f;
    stuckTimer = 0.0f;

    onGround = true;
    isCrouching = false;
    alive = true;
}

void Bot::load()
{
    model.load("assets/textures/player/team2.png");
    model.setAnimationState(PlayerAnimationState::Idle);
}


void Bot::reset(glm::vec3 position, glm::vec3 lookTarget)
{
    alive = true;
    aiState = BotAIState::Idle;
    dangerPosition = glm::vec3(0.0f);
    targetPosition = glm::vec3(0.0f);
    dodgeDirection = glm::vec3(0.0f);
    lastMoveDirection = glm::vec3(0.0f);
    throwDecisionTimer = 0.0f;
    dodgeTimer = 0.0f;
    dodgeCrouchTimer = 0.0f;
    dodgeCrouchCooldown = 0.0f;
    escapeTimer = 0.0f;
    stuckTimer = 0.0f;

    setPosition(position);
    lookAt(lookTarget);
    model.setAnimationState(PlayerAnimationState::Idle);
}

void Bot::update(float deltaTime)
{
    if (!alive)
    {
        return;
    }

    model.update(deltaTime);
}

void Bot::updateAI(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player, const Arena& arena)
{
    if (!alive)
    {
        return;
    }

    model.update(deltaTime);
    updateDecision(deltaTime, collisionSystem, bombManager, player, arena);
    updateAnimation();
}

void Bot::updateDecision(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player, const Arena& arena)
{
    if (throwDecisionTimer > 0.0f)
    {
        throwDecisionTimer -= deltaTime;
    }

    if (dodgeTimer > 0.0f)
    {
        dodgeTimer -= deltaTime;
    }

    if (dodgeCrouchTimer > 0.0f)
    {
        dodgeCrouchTimer -= deltaTime;
    }

    if (dodgeCrouchCooldown > 0.0f)
    {
        dodgeCrouchCooldown -= deltaTime;
    }

    if (escapeTimer > 0.0f)
    {
        escapeTimer -= deltaTime;
    }

    if (bombManager.isBombHeldBy(1))
    {
        bombManager.setHeldBombPosition(1, getHeldBombPosition());
    }

    glm::vec3 foundDanger;

    if (bombManager.findDangerousBombPosition(position + glm::vec3(0.0f, currentHeight * 0.5f, 0.0f), 2.5f, 1.8f, foundDanger))
    {
        dangerPosition = foundDanger;
        escapeTimer = std::max(escapeTimer, randomFloat(1.0f, 1.8f));
        aiState = BotAIState::EscapingExplosion;
    }

    if (bombManager.isBombHeldBy(1))
    {
        aiState = BotAIState::HoldingBomb;
        updateHoldingBomb(deltaTime, collisionSystem, bombManager, player);
        return;
    }

    if (aiState == BotAIState::EscapingExplosion && escapeTimer > 0.0f)
    {
        updateEscaping(deltaTime, collisionSystem);
        return;
    }

    if (bombManager.isBombHeldBy(0))
    {
        aiState = BotAIState::DodgingPlayerBomb;
        updateDodging(deltaTime, collisionSystem, player);
        return;
    }

    updateSearching(deltaTime, collisionSystem, bombManager);
}

void Bot::updateHoldingBomb(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager, Player& player)
{
    glm::vec3 playerFeet = getPlayerFeetPosition(player);
    float distanceToPlayer = horizontalDistance(position, playerFeet);
    float fuseRemaining = bombManager.getHeldBombFuseRemaining(1);

    const float closeDistance = 7.0f;
    const float closeThrowFuseTime = 1.1f;
    const float mediumThrowFuseTime = 2.2f;
    const float farForcedThrowFuseTime = 1.5f;

    if (distanceToPlayer <= closeDistance)
    {
        if (fuseRemaining <= closeThrowFuseTime)
        {
            throwBombAtPlayer(bombManager, player);
            escapeTimer = randomFloat(1.4f, 2.2f);
            aiState = BotAIState::EscapingExplosion;
            return;
        }

        updateDodging(deltaTime, collisionSystem, player);
        bombManager.setHeldBombPosition(1, getHeldBombPosition());
        return;
    }

    if (distanceToPlayer > approachPlayerDistance)
    {
        bool throwNow = false;

        if (fuseRemaining <= farForcedThrowFuseTime)
        {
            throwNow = true;
        }
        else if (throwDecisionTimer <= 0.0f)
        {
            throwNow = randomInt(0, 100) < 40;
            throwDecisionTimer = randomFloat(0.65f, 1.35f);
        }

        if (throwNow)
        {
            throwBombAtPlayer(bombManager, player);
            escapeTimer = randomFloat(1.4f, 2.2f);
            aiState = BotAIState::EscapingExplosion;
            return;
        }

        moveBot(getHorizontalDirectionTo(playerFeet), moveSpeed, deltaTime, collisionSystem, false);
        bombManager.setHeldBombPosition(1, getHeldBombPosition());
        return;
    }

    if (fuseRemaining <= mediumThrowFuseTime)
    {
        throwBombAtPlayer(bombManager, player);
        escapeTimer = randomFloat(1.4f, 2.2f);
        aiState = BotAIState::EscapingExplosion;
        return;
    }

    updateDodging(deltaTime, collisionSystem, player);
    bombManager.setHeldBombPosition(1, getHeldBombPosition());
}

void Bot::updateDodging(float deltaTime, const CollisionSystem& collisionSystem, Player& player)
{
    if (dodgeTimer <= 0.0f || glm::length(dodgeDirection) <= 0.001f || !canMoveInDirection(dodgeDirection, 1.15f, collisionSystem, currentHeight))
    {
        chooseDodgeDirection(collisionSystem, player);
    }

    bool forceCrouch = dodgeCrouchTimer > 0.0f;

    if (glm::length(dodgeDirection) <= 0.001f)
    {
        lookAt(getPlayerFeetPosition(player));
        moveBot(glm::vec3(0.0f), 0.0f, deltaTime, collisionSystem, false);
        return;
    }

    moveBot(dodgeDirection, forceCrouch ? crouchMoveSpeed : dodgeSpeed, deltaTime, collisionSystem, forceCrouch);
}

void Bot::updateEscaping(float deltaTime, const CollisionSystem& collisionSystem)
{
    glm::vec3 direction = position - dangerPosition;
    direction.y = 0.0f;

    if (glm::length(direction) <= 0.001f)
    {
        direction = -getForwardVector();
    }

    direction = glm::normalize(direction);
    moveBot(direction, dodgeSpeed, deltaTime, collisionSystem, false);
}

void Bot::updateSearching(float deltaTime, const CollisionSystem& collisionSystem, BombManager& bombManager)
{
    glm::vec3 bombPosition;

    if (!bombManager.findNearestPickupBombPosition(position, 80.0f, bombPosition))
    {
        aiState = BotAIState::Idle;
        moveBot(glm::vec3(0.0f), 0.0f, deltaTime, collisionSystem, false);
        return;
    }

    targetPosition = bombPosition;

    if (horizontalDistance(position, bombPosition) <= pickupRange)
    {
        if (bombManager.tryPickupNearestBomb(1, position, standingHeight, pickupRange, pickupVerticalRange))
        {
            aiState = BotAIState::HoldingBomb;
            throwDecisionTimer = randomFloat(0.65f, 1.35f);
            bombManager.setHeldBombPosition(1, getHeldBombPosition());
            return;
        }
    }

    aiState = BotAIState::MovingToBomb;
    moveBot(getHorizontalDirectionTo(bombPosition), moveSpeed, deltaTime, collisionSystem, false);
}

void Bot::updateIdle(float deltaTime, const CollisionSystem& collisionSystem, Player& player)
{
    lookAt(getPlayerFeetPosition(player));
    moveBot(glm::vec3(0.0f), 0.0f, deltaTime, collisionSystem, false);
}

void Bot::moveBot(glm::vec3 direction, float speed, float deltaTime, const CollisionSystem& collisionSystem, bool forceCrouch)
{
    bool hasDirection = glm::length(direction) > 0.001f && speed > 0.001f;

    if (hasDirection)
    {
        direction = glm::normalize(direction);
    }
    else
    {
        direction = glm::vec3(0.0f);
        speed = 0.0f;
    }

    verticalVelocity -= gravity * deltaTime;

    if (forceCrouch)
    {
        currentHeight = crouchHeight;
        isCrouching = true;
    }
    else if (isCrouching && canStand(collisionSystem))
    {
        currentHeight = standingHeight;
        isCrouching = false;
    }

    if (hasDirection && !canMoveInDirection(direction, 1.05f, collisionSystem, currentHeight) && !canJumpOneBlock(direction, collisionSystem))
    {
        glm::vec3 safeDirection = findSafeMoveDirection(direction, collisionSystem, currentHeight);

        if (glm::length(safeDirection) > 0.001f)
        {
            direction = safeDirection;
        }
        else
        {
            direction = glm::vec3(0.0f);
            hasDirection = false;
            speed = 0.0f;
        }
    }

    if (hasDirection)
    {
        lookAt(position + direction);
    }

    if (hasDirection && onGround && !forceCrouch && canJumpOneBlock(direction, collisionSystem))
    {
        currentHeight = standingHeight;
        isCrouching = false;
        verticalVelocity = jumpStrength;
        onGround = false;
    }

    updateMoveSpeedAndDirection(direction, speed, deltaTime);

    glm::vec3 moveDirection = currentMoveDirection;
    float moveSpeedValue = currentMoveSpeed;

    CollisionMoveResult result = testMove(moveDirection, moveSpeedValue, deltaTime, collisionSystem, currentHeight);

    if ((result.hitX || result.hitZ) && hasDirection)
    {
        glm::vec3 safeDirection = findSafeMoveDirection(direction, collisionSystem, currentHeight);

        if (glm::length(safeDirection) > 0.001f)
        {
            currentMoveSpeed *= 0.45f;
            updateMoveSpeedAndDirection(safeDirection, speed * 0.65f, deltaTime);
            moveDirection = currentMoveDirection;
            moveSpeedValue = currentMoveSpeed;
            result = testMove(moveDirection, moveSpeedValue, deltaTime, collisionSystem, currentHeight);
        }
    }

    if ((result.hitX || result.hitZ) && !forceCrouch && currentHeight > crouchHeight + 0.01f)
    {
        updateMoveSpeedAndDirection(moveDirection, crouchMoveSpeed, deltaTime);
        CollisionMoveResult crouchResult = testMove(currentMoveDirection, currentMoveSpeed, deltaTime, collisionSystem, crouchHeight);

        if (!crouchResult.hitX && !crouchResult.hitZ)
        {
            currentHeight = crouchHeight;
            isCrouching = true;
            result = crouchResult;
        }
    }

    if ((result.hitX || result.hitZ) && hasDirection)
    {
        dodgeTimer = 0.0f;
        dodgeDirection = glm::vec3(0.0f);
        currentMoveDirection = glm::vec3(0.0f);
        currentMoveSpeed = 0.0f;
        result = testMove(glm::vec3(0.0f), 0.0f, deltaTime, collisionSystem, currentHeight);
    }

    glm::vec3 oldPosition = position;
    position = result.position - glm::vec3(0.0f, currentHeight, 0.0f);
    onGround = result.onGround;

    if (result.hitY)
    {
        verticalVelocity = 0.0f;
    }

    if (onGround && verticalVelocity < 0.0f)
    {
        verticalVelocity = 0.0f;
    }

    if (currentMoveSpeed <= 0.001f)
    {
        velocity.x = 0.0f;
        velocity.z = 0.0f;
    }
    else
    {
        velocity.x = (position.x - oldPosition.x) / std::max(deltaTime, 0.0001f);
        velocity.z = (position.z - oldPosition.z) / std::max(deltaTime, 0.0001f);
        lastMoveDirection = currentMoveDirection;
    }

    velocity.y = verticalVelocity;
}

void Bot::updateMoveSpeedAndDirection(glm::vec3 inputDirection, float desiredMaxSpeed, float deltaTime)
{
    bool hasInput = glm::length(inputDirection) > 0.001f && desiredMaxSpeed > 0.001f;

    if (!hasInput)
    {
        currentMoveDirection = glm::vec3(0.0f);
        currentMoveSpeed = 0.0f;
        return;
    }

    inputDirection = glm::normalize(inputDirection);

    float maxAllowedSpeed = std::min(desiredMaxSpeed, maxMoveSpeed);

    if (isCrouching)
    {
        maxAllowedSpeed = std::min(maxAllowedSpeed, crouchMaxMoveSpeed);
    }

    if (currentMoveSpeed <= 0.001f || glm::length(currentMoveDirection) <= 0.001f)
    {
        currentMoveSpeed = std::min(startMoveSpeed, maxAllowedSpeed);
        currentMoveDirection = inputDirection;
        return;
    }

    currentMoveDirection = glm::normalize(currentMoveDirection);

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
            currentMoveSpeed = std::min(startMoveSpeed, maxAllowedSpeed);
        }
    }

    currentMoveDirection = inputDirection;
    currentMoveSpeed += moveAcceleration * deltaTime;

    if (currentMoveSpeed > maxAllowedSpeed)
    {
        currentMoveSpeed = maxAllowedSpeed;
    }
}

CollisionMoveResult Bot::testMove(glm::vec3 direction, float speed, float deltaTime, const CollisionSystem& collisionSystem, float height) const
{
    glm::vec3 headPosition = position + glm::vec3(0.0f, height, 0.0f);
    glm::vec3 moveVelocity = glm::vec3(direction.x * speed, verticalVelocity, direction.z * speed);


    return collisionSystem.movePlayer(headPosition, moveVelocity, deltaTime, height, collisionRadius);
}

bool Bot::canStand(const CollisionSystem& collisionSystem) const
{
    glm::vec3 headPosition = position + glm::vec3(0.0f, standingHeight, 0.0f);
    return !collisionSystem.isPlayerColliding(headPosition, standingHeight, collisionRadius);
}

void Bot::updateAnimation()
{
    bool isMoving = glm::length(glm::vec2(velocity.x, velocity.z)) > 0.15f;

    if (!onGround)
    {
        model.setAnimationState(PlayerAnimationState::Jump);
        return;
    }

    if (isCrouching)
    {
        if (isMoving)
        {
            model.setAnimationState(PlayerAnimationState::CrouchWalk);
        }
        else
        {
            model.setAnimationState(PlayerAnimationState::Crouch);
        }

        return;
    }

    if (isMoving)
    {
        model.setAnimationState(PlayerAnimationState::Run);
    }
    else
    {
        model.setAnimationState(PlayerAnimationState::Idle);
    }
}

void Bot::chooseDodgeDirection(const CollisionSystem& collisionSystem, Player& player)
{
    glm::vec3 playerFeet = getPlayerFeetPosition(player);
    glm::vec3 away = position - playerFeet;
    away.y = 0.0f;

    if (glm::length(away) <= 0.001f)
    {
        away = -player.getCamera().getMoveForward();
    }

    away = glm::normalize(away);

    glm::vec3 side = glm::normalize(glm::vec3(-away.z, 0.0f, away.x));

    if (randomBool())
    {
        side = -side;
    }

    std::vector<glm::vec3> candidates;

    candidates.push_back(glm::normalize(away * 1.20f + side * 0.75f));
    candidates.push_back(glm::normalize(away * 1.20f - side * 0.75f));
    candidates.push_back(glm::normalize(away * 0.70f + side * 1.25f));
    candidates.push_back(glm::normalize(away * 0.70f - side * 1.25f));
    candidates.push_back(glm::normalize(away));
    candidates.push_back(glm::normalize(side));
    candidates.push_back(glm::normalize(-side));

    glm::vec3 bestDirection = glm::vec3(0.0f);
    float bestScore = 0.0f;
    int startIndex = randomInt(0, (int)candidates.size() - 1);

    for (int i = 0; i < (int)candidates.size(); i++)
    {
        glm::vec3 candidate = candidates[(startIndex + i) % candidates.size()];
        float clearance = getMoveClearance(candidate, collisionSystem, standingHeight);

        if (clearance > bestScore)
        {
            bestScore = clearance;
            bestDirection = candidate;
        }
    }

    if (bestScore >= 1.55f)
    {
        dodgeDirection = bestDirection;
        dodgeTimer = randomFloat(0.35f, 0.70f);

        if (dodgeCrouchCooldown <= 0.0f && randomInt(0, 100) < 4)
        {
            dodgeCrouchTimer = randomFloat(0.20f, 0.40f);
            dodgeCrouchCooldown = randomFloat(4.0f, 6.0f);
        }

        return;
    }

    for (int i = 0; i < (int)candidates.size(); i++)
    {
        glm::vec3 candidate = candidates[(startIndex + i) % candidates.size()];

        if (canJumpOneBlock(candidate, collisionSystem))
        {
            dodgeDirection = candidate;
            dodgeTimer = randomFloat(0.25f, 0.45f);
            return;
        }
    }

    if (bestScore >= 0.85f)
    {
        dodgeDirection = bestDirection;
        dodgeTimer = randomFloat(0.20f, 0.35f);
        return;
    }

    dodgeDirection = glm::vec3(0.0f);
    dodgeTimer = randomFloat(0.18f, 0.30f);
}

bool Bot::canMoveInDirection(glm::vec3 direction, float distance, const CollisionSystem& collisionSystem, float height) const
{
    direction.y = 0.0f;

    if (glm::length(direction) <= 0.001f)
    {
        return false;
    }

    direction = glm::normalize(direction);

    glm::vec3 headPosition = position + glm::vec3(0.0f, height, 0.0f);
    glm::vec3 moveVelocity = glm::vec3(direction.x * distance, 0.0f, direction.z * distance);
    CollisionMoveResult result = collisionSystem.movePlayer(headPosition, moveVelocity, 1.0f, height, collisionRadius);

    return !result.hitX && !result.hitZ;
}

float Bot::getMoveClearance(glm::vec3 direction, const CollisionSystem& collisionSystem, float height) const
{
    direction.y = 0.0f;

    if (glm::length(direction) <= 0.001f)
    {
        return 0.0f;
    }

    direction = glm::normalize(direction);

    float clearance = 0.0f;

    for (float distance = 0.45f; distance <= 3.0f; distance += 0.35f)
    {
        if (!canMoveInDirection(direction, distance, collisionSystem, height))
        {
            break;
        }

        clearance = distance;
    }

    return clearance;
}

glm::vec3 Bot::findSafeMoveDirection(glm::vec3 preferredDirection, const CollisionSystem& collisionSystem, float height) const
{
    preferredDirection.y = 0.0f;

    if (glm::length(preferredDirection) <= 0.001f)
    {
        return glm::vec3(0.0f);
    }

    preferredDirection = glm::normalize(preferredDirection);

    glm::vec3 sideA = glm::normalize(glm::vec3(-preferredDirection.z, 0.0f, preferredDirection.x));
    glm::vec3 sideB = -sideA;

    std::vector<glm::vec3> candidates;
    candidates.push_back(glm::normalize(preferredDirection * 0.70f + sideA * 1.10f));
    candidates.push_back(glm::normalize(preferredDirection * 0.70f + sideB * 1.10f));
    candidates.push_back(sideA);
    candidates.push_back(sideB);
    candidates.push_back(glm::normalize(-preferredDirection * 0.35f + sideA));
    candidates.push_back(glm::normalize(-preferredDirection * 0.35f + sideB));

    glm::vec3 bestDirection = glm::vec3(0.0f);
    float bestScore = 0.0f;

    for (const glm::vec3& candidate : candidates)
    {
        float clearance = getMoveClearance(candidate, collisionSystem, height);

        if (clearance > bestScore)
        {
            bestScore = clearance;
            bestDirection = candidate;
        }
    }

    if (bestScore < 0.75f)
    {
        return glm::vec3(0.0f);
    }

    return bestDirection;
}

bool Bot::canJumpOneBlock(glm::vec3 direction, const CollisionSystem& collisionSystem) const
{
    direction.y = 0.0f;

    if (glm::length(direction) <= 0.001f)
    {
        return false;
    }

    direction = glm::normalize(direction);

    glm::vec3 forwardFeet = position + direction * 0.85f;
    glm::vec3 forwardHead = forwardFeet + glm::vec3(0.0f, standingHeight, 0.0f);

    if (!collisionSystem.isPlayerColliding(forwardHead, standingHeight, collisionRadius))
    {
        return false;
    }

    glm::vec3 jumpFeet = forwardFeet + glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 jumpHead = jumpFeet + glm::vec3(0.0f, standingHeight, 0.0f);

    if (collisionSystem.isPlayerColliding(jumpHead, standingHeight, collisionRadius))
    {
        return false;
    }

    glm::vec3 supportHead = jumpHead - glm::vec3(0.0f, 0.08f, 0.0f);

    return collisionSystem.isPlayerColliding(supportHead, standingHeight, collisionRadius);
}


void Bot::throwBombAtPlayer(BombManager& bombManager, Player& player)
{
    glm::vec3 heldPosition = getHeldBombPosition();
    glm::vec3 target = player.getPosition() - glm::vec3(0.0f, 0.45f, 0.0f);

    if (randomBool())
    {
        glm::vec3 playerVelocity = player.getVelocity();
        glm::vec3 horizontalVelocity = glm::vec3(playerVelocity.x, 0.0f, playerVelocity.z);
        float predictionDistance = randomFloat(2.0f, 4.5f);

        if (glm::length(horizontalVelocity) > 0.5f)
        {
            target += glm::normalize(horizontalVelocity) * predictionDistance;
        }
        else
        {
            target += player.getCamera().getMoveForward() * predictionDistance;
        }
    }

    target.x += randomFloat(-0.7f, 0.7f);
    target.z += randomFloat(-0.7f, 0.7f);

    glm::vec3 direction = target - heldPosition;

    if (glm::length(direction) <= 0.001f)
    {
        direction = getForwardVector();
    }

    direction = glm::normalize(direction);

    if (direction.y < 0.05f)
    {
        direction.y = 0.05f;
        direction = glm::normalize(direction);
    }

    if (bombManager.throwHeldBombFrom(1, heldPosition, direction, velocity * 0.35f))
    {
        dangerPosition = heldPosition;
        throwDecisionTimer = randomFloat(0.35f, 1.0f);
    }
}

void Bot::setPosition(glm::vec3 position)
{
    this->position = position;
    velocity = glm::vec3(0.0f);
    currentMoveDirection = glm::vec3(0.0f);
    currentMoveSpeed = 0.0f;
    verticalVelocity = 0.0f;
    currentHeight = standingHeight;
    isCrouching = false;
    onGround = true;
}

void Bot::setRotationY(float rotationY)
{
    this->rotationY = rotationY;
}

void Bot::lookAt(glm::vec3 target)
{
    glm::vec3 direction = target - position;
    direction.y = 0.0f;

    if (glm::length(direction) < 0.001f)
    {
        return;
    }

    direction = glm::normalize(direction);
    rotationY = glm::degrees(std::atan2(direction.x, direction.z));
}

void Bot::setAnimationState(PlayerAnimationState state)
{
    model.setAnimationState(state);
}

PlayerAnimationState Bot::getAnimationState() const
{
    return model.getAnimationState();
}

std::string Bot::getAnimationStateName() const
{
    return model.getAnimationStateName();
}

std::string Bot::getAIStateName() const
{
    if (aiState == BotAIState::Idle)
    {
        return "Idle";
    }

    if (aiState == BotAIState::SearchingBomb)
    {
        return "SearchingBomb";
    }

    if (aiState == BotAIState::MovingToBomb)
    {
        return "MovingToBomb";
    }

    if (aiState == BotAIState::HoldingBomb)
    {
        return "HoldingBomb";
    }

    if (aiState == BotAIState::DodgingPlayerBomb)
    {
        return "DodgingPlayerBomb";
    }

    if (aiState == BotAIState::EscapingExplosion)
    {
        return "EscapingExplosion";
    }

    return "Unknown";
}

glm::vec3 Bot::getPosition() const
{
    return position;
}

float Bot::getCurrentHeight() const
{
    return currentHeight;
}

float Bot::getCollisionRadius() const
{
    return collisionRadius;
}

bool Bot::isAlive() const
{
    return alive;
}

void Bot::destroy()
{
    alive = false;
    velocity = glm::vec3(0.0f);
    currentMoveDirection = glm::vec3(0.0f);
    currentMoveSpeed = 0.0f;
    verticalVelocity = 0.0f;
    aiState = BotAIState::Idle;
}

glm::vec3 Bot::getForwardVector() const
{
    float radians = glm::radians(rotationY);
    return glm::normalize(glm::vec3(std::sin(radians), 0.0f, std::cos(radians)));
}

glm::vec3 Bot::getRightVector() const
{
    glm::vec3 forward = getForwardVector();
    return glm::normalize(glm::vec3(forward.z, 0.0f, -forward.x));
}

glm::vec3 Bot::getHeldBombPosition() const
{
    return position + glm::vec3(0.0f, currentHeight * 0.72f, 0.0f) + getForwardVector() * 0.43f + getRightVector() * 0.22f;
}

glm::vec3 Bot::getPlayerFeetPosition(Player& player) const
{
    glm::vec3 playerPosition = player.getPosition();
    playerPosition.y -= player.getCurrentHeight();
    return playerPosition;
}

glm::vec3 Bot::getHorizontalDirectionTo(glm::vec3 target) const
{
    glm::vec3 direction = target - position;
    direction.y = 0.0f;

    if (glm::length(direction) <= 0.001f)
    {
        return glm::vec3(0.0f);
    }

    return glm::normalize(direction);
}

float Bot::horizontalDistance(glm::vec3 a, glm::vec3 b) const
{
    glm::vec2 a2 = glm::vec2(a.x, a.z);
    glm::vec2 b2 = glm::vec2(b.x, b.z);
    return glm::length(a2 - b2);
}

float Bot::randomFloat(float min, float max) const
{
    if (max <= min)
    {
        return min;
    }

    float t = (float)rand() / (float)RAND_MAX;
    return min + (max - min) * t;
}

int Bot::randomInt(int min, int max) const
{
    if (max <= min)
    {
        return min;
    }

    return min + rand() % (max - min + 1);
}

bool Bot::randomBool() const
{
    return randomInt(0, 1) == 1;
}

void Bot::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    if (!alive)
    {
        return;
    }

    model.draw(shader, P, V, position, rotationY, scale, cameraPosition, lights);
}
