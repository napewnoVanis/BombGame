#include "BombManager.h"

#include "ExplosionSystem.h"
#include "Bot.h"
#include "../core/Input.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <string>

BombManager::BombManager()
{
    spawnTimer = 0.0f;
    spawnInterval = 3.0f;
    pickupLifetime = 12.0f;
    fuseDuration = 5.0f;
    bombRadius = 0.38f;
    bombScale = 0.92f;
    firstPersonBombScale = 0.68f;
    explosionRadius = 2.5f;
    throwPower = 25.0f;
    throwUpBoost = 3.2f;
    playerVelocityThrowFactor = 0.55f;
    gravity = 18.0f;
    bounceFactor = 0.62f;
    groundDamping = 0.78f;
    minStopSpeed = 0.35f;
    pickupDistance = 2.4f;
    pickupVerticalDistance = 2.4f;
    maxResistance = 3;
    maxWorldBombs = 4;
    physicsSubsteps = 5;
    playerHit = false;
}

void BombManager::load()
{
    bombBodyModel.loadFilteredFromFile("assets/models/Bomb.obj", {"sphere"});
    setupBombModel(bombBodyModel);

    for (int i = 0; i < 6; i++)
    {
        fuseModels[i].loadFilteredFromFile("assets/models/Bomb.obj", {std::to_string(i + 1) + "_none"});
        setupFuseModel(fuseModels[i], glm::vec4(0.16f, 0.10f, 0.04f, 1.0f));
    }
}


void BombManager::reset()
{
    bombs.clear();
    explosionLights.clear();
    pendingExplosionEvents.clear();
    spawnTimer = 0.0f;
    playerHit = false;
}

void BombManager::setupBombModel(Model& model)
{
    model.setColor(glm::vec4(1.0f));
    model.setDiffuseTexture("assets/textures/bomb.png");
    model.setMaterialDiffuseTexture("m_ba645b80-2f1a-089b-2773-9142fb68c6f8", "assets/textures/bomb.png");
    model.setLightingSettings(0.35f, 0.12f, 24.0f);
    model.setMaterialLightingSettings("m_ba645b80-2f1a-089b-2773-9142fb68c6f8", 0.35f, 0.12f, 24.0f);
    model.setHeightSettings(0.0f, 1);
    model.setUvRandomRotation(false);
}

void BombManager::setupFuseModel(Model& model, glm::vec4 color)
{
    setFuseModelColor(model, color);
    model.setLightingSettings(0.75f, 0.02f, 8.0f);
    model.setMaterialLightingSettings("none", 0.75f, 0.02f, 8.0f);
    model.setHeightSettings(0.0f, 1);
    model.setUvRandomRotation(false);
}

void BombManager::setFuseModelColor(Model& model, glm::vec4 color)
{
    model.setColor(color);
    model.setMaterialColor("none", color);
}

void BombManager::update(float deltaTime, Arena& arena, Player& player, Bot& bot)
{
    handlePlayerAction(player);
    updateSpawning(deltaTime, arena);
    updateBombs(deltaTime, arena, player, bot);
    updateExplosionLights(deltaTime);
}

void BombManager::updateMultiplayerHost(float deltaTime, Arena& arena, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit)
{
    hostHit = false;
    clientHit = false;

    handlePlayerAction(hostPlayer);
    updateSpawning(deltaTime, arena);
    updateMultiplayerBombs(deltaTime, arena, hostPlayer, clientState, hostHit, clientHit);
    updateExplosionLights(deltaTime);
}

void BombManager::updateClientVisuals(float deltaTime)
{
    updateExplosionLights(deltaTime);
}

void BombManager::handleMultiplayerAction(int holderId, glm::vec3 headPosition, float height, glm::vec3 forward, glm::vec3 inheritedVelocity)
{
    if (holderId < 0)
    {
        return;
    }

    if (glm::length(forward) <= 0.001f)
    {
        return;
    }

    forward = glm::normalize(forward);

    Bomb* heldBomb = getHeldBomb(holderId);

    if (heldBomb != nullptr)
    {
        glm::vec3 throwPosition = headPosition + forward * 0.62f + glm::vec3(0.0f, -0.32f, 0.0f);
        throwHeldBombFrom(holderId, throwPosition, forward, inheritedVelocity);
        return;
    }

    glm::vec3 feetPosition = headPosition - glm::vec3(0.0f, height, 0.0f);
    tryPickupNearestBomb(holderId, feetPosition, height, pickupDistance, pickupVerticalDistance);
}

std::vector<BombSnapshot> BombManager::createSnapshot() const
{
    std::vector<BombSnapshot> snapshot;

    for (const Bomb& bomb : bombs)
    {
        BombSnapshot bombSnapshot;
        bombSnapshot.state = (int)bomb.state;
        bombSnapshot.position = bomb.position;
        bombSnapshot.velocity = bomb.velocity;
        bombSnapshot.radius = bomb.radius;
        bombSnapshot.pickupLifeRemaining = bomb.pickupLifeRemaining;
        bombSnapshot.fuseRemaining = bomb.fuseRemaining;
        bombSnapshot.fuseDuration = bomb.fuseDuration;
        bombSnapshot.fuseStarted = bomb.fuseStarted;
        bombSnapshot.holderId = bomb.holderId;
        bombSnapshot.lastHolderId = bomb.lastHolderId;
        bombSnapshot.holderIgnoreTimer = bomb.holderIgnoreTimer;

        snapshot.push_back(bombSnapshot);
    }

    return snapshot;
}

void BombManager::applySnapshot(const std::vector<BombSnapshot>& snapshot)
{
    bombs.clear();

    for (const BombSnapshot& bombSnapshot : snapshot)
    {
        Bomb bomb;
        bomb.state = (BombState)bombSnapshot.state;
        bomb.position = bombSnapshot.position;
        bomb.velocity = bombSnapshot.velocity;
        bomb.radius = bombSnapshot.radius;
        bomb.pickupLifeRemaining = bombSnapshot.pickupLifeRemaining;
        bomb.fuseRemaining = bombSnapshot.fuseRemaining;
        bomb.fuseDuration = bombSnapshot.fuseDuration;
        bomb.fuseStarted = bombSnapshot.fuseStarted;
        bomb.holderId = bombSnapshot.holderId;
        bomb.lastHolderId = bombSnapshot.lastHolderId;
        bomb.holderIgnoreTimer = bombSnapshot.holderIgnoreTimer;

        bombs.push_back(bomb);
    }
}

void BombManager::addExplosionVisual(glm::vec3 position)
{
    ExplosionLight light;
    light.position = position;
    light.age = 0.0f;
    light.duration = 0.28f;
    light.maxPower = 7500.0f;

    explosionLights.push_back(light);
}

std::vector<glm::vec3> BombManager::consumeExplosionEvents()
{
    std::vector<glm::vec3> result = pendingExplosionEvents;
    pendingExplosionEvents.clear();
    return result;
}

bool BombManager::hasPlayerBeenHit() const
{
    return playerHit;
}

void BombManager::clearPlayerHit()
{
    playerHit = false;
}

void BombManager::handlePlayerAction(Player& player)
{
    if (player.getDebugMode())
    {
        return;
    }

    if (!Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))
    {
        return;
    }

    Bomb* heldBomb = getHeldBomb(0);

    if (heldBomb != nullptr)
    {
        throwHeldBomb(*heldBomb, player);
        return;
    }

    Bomb* pickupBombPointer = findPickupBomb(player);

    if (pickupBombPointer != nullptr)
    {
        pickupBomb(*pickupBombPointer, 0);
    }
}


bool BombManager::isBombHeldBy(int holderId) const
{
    for (const Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::Held && bomb.holderId == holderId)
        {
            return true;
        }
    }

    return false;
}

float BombManager::getHeldBombFuseRemaining(int holderId) const
{
    for (const Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::Held && bomb.holderId == holderId)
        {
            return bomb.fuseRemaining;
        }
    }

    return 999.0f;
}

bool BombManager::tryPickupNearestBomb(int holderId, glm::vec3 holderPosition, float holderHeight, float pickupRange, float verticalRange)
{
    Bomb* result = nullptr;
    float bestDistance = pickupRange;
    float holderFeetY = holderPosition.y;
    float holderHeadY = holderPosition.y + holderHeight;

    for (Bomb& bomb : bombs)
    {
        if (!bomb.canBePickedUp())
        {
            continue;
        }

        glm::vec2 holderXZ = glm::vec2(holderPosition.x, holderPosition.z);
        glm::vec2 bombXZ = glm::vec2(bomb.position.x, bomb.position.z);
        float horizontalDistance = glm::length(bombXZ - holderXZ);
        float clampedY = std::clamp(bomb.position.y, holderFeetY, holderHeadY);
        float verticalDistance = std::abs(bomb.position.y - clampedY);

        if (horizontalDistance > bestDistance)
        {
            continue;
        }

        if (verticalDistance > verticalRange)
        {
            continue;
        }

        bestDistance = horizontalDistance;
        result = &bomb;
    }

    if (result == nullptr)
    {
        return false;
    }

    pickupBomb(*result, holderId);
    return true;
}

bool BombManager::throwHeldBombFrom(int holderId, glm::vec3 throwPosition, glm::vec3 direction, glm::vec3 inheritedVelocity)
{
    Bomb* heldBomb = getHeldBomb(holderId);

    if (heldBomb == nullptr)
    {
        return false;
    }

    if (glm::length(direction) <= 0.001f)
    {
        return false;
    }

    direction = glm::normalize(direction);

    heldBomb->state = BombState::Thrown;
    heldBomb->holderId = -1;
    heldBomb->lastHolderId = holderId;
    heldBomb->holderIgnoreTimer = 0.18f;
    heldBomb->position = throwPosition + direction * 0.95f;
    heldBomb->velocity = direction * throwPower + glm::vec3(0.0f, throwUpBoost, 0.0f) + inheritedVelocity * playerVelocityThrowFactor;

    return true;
}

bool BombManager::findNearestPickupBombPosition(glm::vec3 position, float maxDistance, glm::vec3& outPosition) const
{
    bool found = false;
    float bestDistance = maxDistance;

    for (const Bomb& bomb : bombs)
    {
        if (!bomb.canBePickedUp())
        {
            continue;
        }

        glm::vec2 positionXZ = glm::vec2(position.x, position.z);
        glm::vec2 bombXZ = glm::vec2(bomb.position.x, bomb.position.z);
        float distance = glm::length(bombXZ - positionXZ);

        if (distance > bestDistance)
        {
            continue;
        }

        bestDistance = distance;
        outPosition = bomb.position;
        found = true;
    }

    return found;
}

bool BombManager::findDangerousBombPosition(glm::vec3 position, float extraRadius, float fuseThreshold, glm::vec3& outPosition) const
{
    bool found = false;
    float dangerDistance = explosionRadius + extraRadius;
    float bestFuse = fuseThreshold;

    for (const Bomb& bomb : bombs)
    {
        if (!bomb.fuseStarted)
        {
            continue;
        }

        if (bomb.fuseRemaining > fuseThreshold)
        {
            continue;
        }

        float distance = glm::length(bomb.position - position);

        if (distance > dangerDistance)
        {
            continue;
        }

        if (bomb.fuseRemaining > bestFuse)
        {
            continue;
        }

        bestFuse = bomb.fuseRemaining;
        outPosition = bomb.position;
        found = true;
    }

    return found;
}

void BombManager::setHeldBombPosition(int holderId, glm::vec3 position)
{
    Bomb* heldBomb = getHeldBomb(holderId);

    if (heldBomb == nullptr)
    {
        return;
    }

    heldBomb->position = position;
    heldBomb->velocity = glm::vec3(0.0f);
}

float BombManager::getExplosionRadius() const
{
    return explosionRadius;
}

void BombManager::updateSpawning(float deltaTime, Arena& arena)
{
    spawnTimer += deltaTime;

    if (spawnTimer < spawnInterval)
    {
        return;
    }

    spawnTimer = 0.0f;

    if (!canSpawnAnotherWorldBomb())
    {
        return;
    }

    spawnWorldBomb(arena);
}

void BombManager::updateBombs(float deltaTime, Arena& arena, Player& player, Bot& bot)
{
    for (Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::Held && bomb.holderId == 0)
        {
            updateHeldBomb(bomb, player);
        }

        if (bomb.state == BombState::Thrown)
        {
            updateThrownBomb(bomb, deltaTime, arena);
        }

        if (bomb.state == BombState::WorldPickup && !bomb.fuseStarted)
        {
            bomb.pickupLifeRemaining -= deltaTime;
        }

        if (bomb.fuseStarted)
        {
            bomb.fuseRemaining -= deltaTime;
        }

        if (bomb.holderIgnoreTimer > 0.0f)
        {
            bomb.holderIgnoreTimer -= deltaTime;
        }
    }

    for (int i = (int)bombs.size() - 1; i >= 0; i--)
    {
        bool shouldRemove = false;

        if (bombs[i].state == BombState::WorldPickup && !bombs[i].fuseStarted && bombs[i].pickupLifeRemaining <= 0.0f)
        {
            shouldRemove = true;
        }

        if (bombs[i].fuseStarted && bombs[i].fuseRemaining <= 0.0f)
        {
            explodeBomb(arena, bombs[i], player, bot);
            shouldRemove = true;
        }

        if (shouldRemove)
        {
            bombs.erase(bombs.begin() + i);
        }
    }
}

void BombManager::updateMultiplayerBombs(float deltaTime, Arena& arena, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit)
{
    for (Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::Held && bomb.holderId == 0)
        {
            updateHeldBomb(bomb, hostPlayer);
        }

        if (bomb.state == BombState::Thrown)
        {
            updateThrownBomb(bomb, deltaTime, arena);
        }

        if (bomb.state == BombState::WorldPickup && !bomb.fuseStarted)
        {
            bomb.pickupLifeRemaining -= deltaTime;
        }

        if (bomb.fuseStarted)
        {
            bomb.fuseRemaining -= deltaTime;
        }

        if (bomb.holderIgnoreTimer > 0.0f)
        {
            bomb.holderIgnoreTimer -= deltaTime;
        }
    }

    for (int i = (int)bombs.size() - 1; i >= 0; i--)
    {
        bool shouldRemove = false;

        if (bombs[i].state == BombState::WorldPickup && !bombs[i].fuseStarted && bombs[i].pickupLifeRemaining <= 0.0f)
        {
            shouldRemove = true;
        }

        if (bombs[i].fuseStarted && bombs[i].fuseRemaining <= 0.0f)
        {
            explodeBombMultiplayer(arena, bombs[i], hostPlayer, clientState, hostHit, clientHit);
            shouldRemove = true;
        }

        if (shouldRemove)
        {
            bombs.erase(bombs.begin() + i);
        }
    }
}

void BombManager::updateExplosionLights(float deltaTime)
{
    for (ExplosionLight& light : explosionLights)
    {
        light.age += deltaTime;
    }

    for (int i = (int)explosionLights.size() - 1; i >= 0; i--)
    {
        if (explosionLights[i].age >= explosionLights[i].duration)
        {
            explosionLights.erase(explosionLights.begin() + i);
        }
    }
}

void BombManager::spawnWorldBomb(Arena& arena)
{
    glm::vec3 position;

    if (!arena.findRandomBombSpawnPosition(position, bombRadius))
    {
        return;
    }

    for (const Bomb& bomb : bombs)
    {
        if (glm::length(bomb.position - position) < 1.0f)
        {
            return;
        }
    }

    bombs.push_back(Bomb::createWorldPickup(position, bombRadius, pickupLifetime, fuseDuration));
}

bool BombManager::canSpawnAnotherWorldBomb() const
{
    int count = 0;

    for (const Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::WorldPickup && !bomb.fuseStarted)
        {
            count++;
        }
    }

    return count < maxWorldBombs;
}

Bomb* BombManager::getHeldBomb(int holderId)
{
    for (Bomb& bomb : bombs)
    {
        if (bomb.isHeldBy(holderId))
        {
            return &bomb;
        }
    }

    return nullptr;
}

Bomb* BombManager::findPickupBomb(const Player& player)
{
    Bomb* result = nullptr;
    float bestDistance = pickupDistance;

    glm::vec3 playerPosition = player.getPosition();
    float playerFeetY = playerPosition.y - player.getCurrentHeight();
    float playerHeadY = playerPosition.y;

    for (Bomb& bomb : bombs)
    {
        if (!bomb.canBePickedUp())
        {
            continue;
        }

        glm::vec2 playerXZ = glm::vec2(playerPosition.x, playerPosition.z);
        glm::vec2 bombXZ = glm::vec2(bomb.position.x, bomb.position.z);

        float horizontalDistance = glm::length(bombXZ - playerXZ);
        float clampedY = std::clamp(bomb.position.y, playerFeetY, playerHeadY);
        float verticalDistance = std::abs(bomb.position.y - clampedY);

        if (horizontalDistance > bestDistance)
        {
            continue;
        }

        if (verticalDistance > pickupVerticalDistance)
        {
            continue;
        }

        bestDistance = horizontalDistance;
        result = &bomb;
    }

    return result;
}

void BombManager::pickupBomb(Bomb& bomb, int holderId)
{
    bomb.state = BombState::Held;
    bomb.holderId = holderId;
    bomb.velocity = glm::vec3(0.0f);
    bomb.holderIgnoreTimer = 0.0f;
    bomb.pickupLifeRemaining = 0.0f;

    if (!bomb.fuseStarted)
    {
        bomb.fuseStarted = true;
        bomb.fuseRemaining = bomb.fuseDuration;
    }
}

void BombManager::throwHeldBomb(Bomb& bomb, Player& player)
{
    glm::vec3 cameraPosition = player.getCamera().getPosition();
    glm::vec3 front = player.getCamera().getFront();

    bomb.state = BombState::Thrown;
    bomb.holderId = -1;
    bomb.lastHolderId = 0;
    bomb.holderIgnoreTimer = 0.18f;
    bomb.position = cameraPosition + front * 0.95f;
    bomb.velocity = front * throwPower + glm::vec3(0.0f, throwUpBoost, 0.0f) + player.getVelocity() * playerVelocityThrowFactor;
}

void BombManager::explodeBomb(Arena& arena, Bomb& bomb, Player& player, Bot& bot)
{
    glm::vec3 playerHead = player.getPosition();
    glm::vec3 playerFeet = playerHead - glm::vec3(0.0f, player.getCurrentHeight(), 0.0f);

    bool hitPlayer = canExplosionHitCharacter(arena, bomb.position, playerFeet, player.getCurrentHeight(), player.getCollisionRadius());
    bool hitBot = bot.isAlive() && canExplosionHitCharacter(arena, bomb.position, bot.getPosition(), bot.getCurrentHeight(), bot.getCollisionRadius());

    ExplosionSystem::applyExplosion(arena, bomb.position, explosionRadius, maxResistance);

    if (hitPlayer)
    {
        playerHit = true;
    }

    if (hitBot)
    {
        bot.destroy();

        if (!bomb.isHeldBy(1))
        {
            dropHeldBombFrom(1, bot.getPosition() + glm::vec3(0.0f, 1.0f, 0.0f));
        }
    }

    addExplosionVisual(bomb.position);
}

void BombManager::explodeBombMultiplayer(Arena& arena, Bomb& bomb, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit)
{
    glm::vec3 hostHead = hostPlayer.getPosition();
    glm::vec3 hostFeet = hostHead - glm::vec3(0.0f, hostPlayer.getCurrentHeight(), 0.0f);

    bool hitHost = canExplosionHitCharacter(arena, bomb.position, hostFeet, hostPlayer.getCurrentHeight(), hostPlayer.getCollisionRadius());
    bool hitClient = clientState.alive && canExplosionHitCharacter(arena, bomb.position, clientState.feetPosition, clientState.height, clientState.radius);

    ExplosionSystem::applyExplosion(arena, bomb.position, explosionRadius, maxResistance);

    if (hitHost)
    {
        hostHit = true;
    }

    if (hitClient)
    {
        clientHit = true;
    }

    addExplosionVisual(bomb.position);
    pendingExplosionEvents.push_back(bomb.position);
}

void BombManager::updateHeldBomb(Bomb& bomb, Player& player)
{
    glm::vec3 cameraPosition = player.getCamera().getPosition();
    glm::vec3 front = player.getCamera().getFront();
    glm::vec3 right = player.getCamera().getRight();

    bomb.position = cameraPosition + front * 0.62f + right * 0.02f + glm::vec3(0.0f, -0.32f, 0.0f);
    bomb.velocity = glm::vec3(0.0f);
}

void BombManager::updateThrownBomb(Bomb& bomb, float deltaTime, const Arena& arena)
{
    int substeps = physicsSubsteps;

    if (substeps < 1)
    {
        substeps = 1;
    }

    float step = deltaTime / (float)substeps;

    for (int i = 0; i < substeps; i++)
    {
        bomb.velocity.y -= gravity * step;

        bool hitX = false;
        bool hitY = false;
        bool hitZ = false;

        float moveX = bomb.velocity.x * step;
        float moveZ = bomb.velocity.z * step;
        float moveY = bomb.velocity.y * step;

        bomb.position = moveBombAxis(arena, bomb.position, 0, moveX, hitX);
        bomb.position = moveBombAxis(arena, bomb.position, 2, moveZ, hitZ);
        bomb.position = moveBombAxis(arena, bomb.position, 1, moveY, hitY);

        if (hitX)
        {
            bomb.velocity.x = -bomb.velocity.x * bounceFactor;

            float pushDirection = moveX >= 0.0f ? -1.0f : 1.0f;
            bomb.position.x += pushDirection * 0.015f;

            if (isBombColliding(arena, bomb.position))
            {
                bomb.position.x -= pushDirection * 0.015f;
            }
        }

        if (hitZ)
        {
            bomb.velocity.z = -bomb.velocity.z * bounceFactor;

            float pushDirection = moveZ >= 0.0f ? -1.0f : 1.0f;
            bomb.position.z += pushDirection * 0.015f;

            if (isBombColliding(arena, bomb.position))
            {
                bomb.position.z -= pushDirection * 0.015f;
            }
        }

        if (hitY)
        {
            bool hitGround = moveY < 0.0f;

            bomb.velocity.y = -bomb.velocity.y * bounceFactor;

            float pushDirection = moveY >= 0.0f ? -1.0f : 1.0f;
            bomb.position.y += pushDirection * 0.015f;

            if (isBombColliding(arena, bomb.position))
            {
                bomb.position.y -= pushDirection * 0.015f;
            }

            if (hitGround)
            {
                bomb.velocity.x *= groundDamping;
                bomb.velocity.z *= groundDamping;

                if (std::abs(bomb.velocity.y) < minStopSpeed)
                {
                    bomb.velocity.y = 0.0f;
                }
            }
        }

        glm::vec3 horizontalVelocity = glm::vec3(bomb.velocity.x, 0.0f, bomb.velocity.z);

        if (bomb.velocity.y == 0.0f && glm::length(horizontalVelocity) < minStopSpeed)
        {
            bomb.velocity.x = 0.0f;
            bomb.velocity.z = 0.0f;
        }
    }
}

bool BombManager::canExplosionHitCharacter(const Arena& arena, glm::vec3 center, glm::vec3 feetPosition, float height, float radius) const
{
    glm::vec3 targets[3] = {
        feetPosition + glm::vec3(0.0f, std::max(0.30f, radius), 0.0f),
        feetPosition + glm::vec3(0.0f, height * 0.55f, 0.0f),
        feetPosition + glm::vec3(0.0f, height - std::max(0.15f, radius * 0.5f), 0.0f)
    };

    for (const glm::vec3& target : targets)
    {
        float distance = glm::length(center - target);

        if (distance > explosionRadius + radius)
        {
            continue;
        }

        if (!isExplosionBlockedToPoint(arena, center, target))
        {
            return true;
        }
    }

    return false;
}

bool BombManager::isExplosionBlockedToPoint(const Arena& arena, glm::vec3 start, glm::vec3 end) const
{
    float distance = glm::length(end - start);
    int steps = (int)std::ceil(distance * 16.0f);

    if (steps < 1)
    {
        steps = 1;
    }

    int resistance = 0;
    std::vector<glm::ivec3> checkedBlocks;

    for (int i = 1; i <= steps; i++)
    {
        float t = (float)i / (float)steps;
        glm::vec3 point = start + (end - start) * t;
        glm::ivec3 blockPosition = worldToBlock(point);

        if (containsBlock(checkedBlocks, blockPosition))
        {
            continue;
        }

        checkedBlocks.push_back(blockPosition);

        BlockType type;

        if (!arena.tryGetBlockTypeAt(blockPosition, type))
        {
            continue;
        }

        if (type == BlockType::Wall)
        {
            return true;
        }

        resistance += getCharacterExplosionResistance(type);

        if (resistance >= 2)
        {
            return true;
        }
    }

    return false;
}

int BombManager::getCharacterExplosionResistance(BlockType type) const
{
    if (type == BlockType::Wall)
    {
        return 1000000;
    }

    if (type == BlockType::Metal || type == BlockType::Wood || type == BlockType::Color)
    {
        return 2;
    }

    return 1;
}

glm::ivec3 BombManager::worldToBlock(glm::vec3 position) const
{
    return glm::ivec3((int)std::floor(position.x + 0.5f), (int)std::floor(position.y), (int)std::floor(position.z + 0.5f));
}

bool BombManager::containsBlock(const std::vector<glm::ivec3>& blocks, glm::ivec3 position) const
{
    for (const glm::ivec3& block : blocks)
    {
        if (block == position)
        {
            return true;
        }
    }

    return false;
}

void BombManager::dropHeldBombFrom(int holderId, glm::vec3 position)
{
    Bomb* heldBomb = getHeldBomb(holderId);

    if (heldBomb == nullptr)
    {
        return;
    }

    heldBomb->state = BombState::Thrown;
    heldBomb->holderId = -1;
    heldBomb->lastHolderId = holderId;
    heldBomb->holderIgnoreTimer = 0.15f;
    heldBomb->position = position;
    heldBomb->velocity = glm::vec3(0.0f, 3.0f, 0.0f);
}

glm::vec3 BombManager::moveBombAxis(const Arena& arena, glm::vec3 position, int axis, float delta, bool& hitCollision) const
{
    hitCollision = false;

    if (std::abs(delta) <= 0.000001f)
    {
        return position;
    }

    glm::vec3 start = position;

    if (isBombColliding(arena, start))
    {
        hitCollision = true;

        glm::vec3 fixed = start;
        float direction = delta >= 0.0f ? -1.0f : 1.0f;

        for (int i = 0; i < 24; i++)
        {
            fixed[axis] += direction * 0.02f;

            if (!isBombColliding(arena, fixed))
            {
                return fixed;
            }
        }

        return start;
    }

    glm::vec3 end = position;
    end[axis] += delta;

    if (!isBombColliding(arena, end))
    {
        return end;
    }

    hitCollision = true;

    glm::vec3 low = start;
    glm::vec3 high = end;

    for (int i = 0; i < 8; i++)
    {
        glm::vec3 middle = (low + high) * 0.5f;

        if (isBombColliding(arena, middle))
        {
            high = middle;
        }
        else
        {
            low = middle;
        }
    }

    return low;
}

bool BombManager::isBombColliding(const Arena& arena, glm::vec3 position) const
{
    int minX = (int)std::floor(position.x - bombRadius - 0.5f);
    int maxX = (int)std::floor(position.x + bombRadius + 0.5f);
    int minY = (int)std::floor(position.y - bombRadius);
    int maxY = (int)std::floor(position.y + bombRadius);
    int minZ = (int)std::floor(position.z - bombRadius - 0.5f);
    int maxZ = (int)std::floor(position.z + bombRadius + 0.5f);

    for (int x = minX; x <= maxX; x++)
    {
        for (int y = minY; y <= maxY; y++)
        {
            for (int z = minZ; z <= maxZ; z++)
            {
                glm::ivec3 blockPosition = glm::ivec3(x, y, z);

                if (!arena.isSolidAt(blockPosition))
                {
                    continue;
                }

                if (isSphereIntersectingBlock(position, blockPosition))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool BombManager::isSphereIntersectingBlock(glm::vec3 spherePosition, glm::ivec3 blockPosition) const
{
    glm::vec3 blockMin = glm::vec3((float)blockPosition.x - 0.5f, (float)blockPosition.y, (float)blockPosition.z - 0.5f);
    glm::vec3 blockMax = glm::vec3((float)blockPosition.x + 0.5f, (float)blockPosition.y + 1.0f, (float)blockPosition.z + 0.5f);

    float closestX = std::clamp(spherePosition.x, blockMin.x, blockMax.x);
    float closestY = std::clamp(spherePosition.y, blockMin.y, blockMax.y);
    float closestZ = std::clamp(spherePosition.z, blockMin.z, blockMax.z);

    glm::vec3 closestPoint = glm::vec3(closestX, closestY, closestZ);
    float distance = glm::length(spherePosition - closestPoint);

    return distance < bombRadius;
}

void BombManager::drawWorldBombs(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    drawWorldBombsExceptHolder(0, shader, P, V, cameraPosition, lights);
}

void BombManager::drawWorldBombsExceptHolder(int localHolderId, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    for (const Bomb& bomb : bombs)
    {
        if (bomb.state == BombState::Held && bomb.holderId == localHolderId)
        {
            continue;
        }

        glm::mat4 M = glm::mat4(1.0f);
        M = glm::translate(M, bomb.position);
        M = glm::scale(M, glm::vec3(bombScale));

        drawBomb(shader, P, V, M, cameraPosition, lights, bomb.getFuseProgress(), bomb.isFuseActive());
    }
}

void BombManager::drawFirstPersonHeldBomb(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    drawFirstPersonHeldBombForHolder(0, shader, P, V, cameraPosition, lights);
}

void BombManager::drawFirstPersonHeldBombForHolder(int holderId, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    Bomb* heldBomb = getHeldBomb(holderId);

    if (heldBomb == nullptr)
    {
        return;
    }

    glm::mat4 cameraWorld = glm::inverse(V);
    glm::mat4 M = cameraWorld;

    M = glm::translate(M, glm::vec3(0.0f, -0.50f, -0.78f));
    M = glm::rotate(M, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::rotate(M, glm::radians(18.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    M = glm::scale(M, glm::vec3(firstPersonBombScale));

    GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean depthMaskWasEnabled = GL_TRUE;
    GLint depthFunction = GL_LESS;

    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMaskWasEnabled);
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);

    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    drawBomb(shader, P, V, M, cameraPosition, lights, heldBomb->getFuseProgress(), heldBomb->isFuseActive());

    glDepthFunc(depthFunction);
    glDepthMask(depthMaskWasEnabled);

    if (!depthTestWasEnabled)
    {
        glDisable(GL_DEPTH_TEST);
    }
}

void BombManager::drawBomb(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, float fuseProgress, bool fuseActive)
{
    bombBodyModel.draw(shader, P, V, M, cameraPosition, lights);
    drawFuse(shader, P, V, M, cameraPosition, lights, fuseProgress, fuseActive);
}

void BombManager::drawFuse(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, float fuseProgress, bool fuseActive)
{
    GLint previousDepthFunction = GL_LESS;
    GLboolean previousDepthMask = GL_TRUE;

    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunction);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    if (!fuseActive)
    {
        drawFuseCumulativeModel(6, shader, P, V, M, cameraPosition, lights, getFuseBaseColor());
        glDepthFunc(previousDepthFunction);
        glDepthMask(previousDepthMask);
        return;
    }

    int burnedSegments = (int)std::floor(fuseProgress * 6.0f);

    if (burnedSegments < 0)
    {
        burnedSegments = 0;
    }

    if (burnedSegments > 6)
    {
        burnedSegments = 6;
    }

    if (burnedSegments >= 6)
    {
        drawFuseCumulativeModel(6, shader, P, V, M, cameraPosition, lights, getFuseBlackColor());
        glDepthFunc(previousDepthFunction);
        glDepthMask(previousDepthMask);
        return;
    }

    int activeCumulativeIndex = 6 - burnedSegments;

    if (burnedSegments > 0)
    {
        drawFuseCumulativeModel(6, shader, P, V, M, cameraPosition, lights, getFuseBlackColor());
    }

    drawFuseCumulativeModel(activeCumulativeIndex, shader, P, V, M, cameraPosition, lights, getFuseRedColor());

    if (activeCumulativeIndex > 1)
    {
        drawFuseCumulativeModel(activeCumulativeIndex - 1, shader, P, V, M, cameraPosition, lights, getFuseBaseColor());
    }

    glDepthFunc(previousDepthFunction);
    glDepthMask(previousDepthMask);
}

void BombManager::drawFuseCumulativeModel(int cumulativeIndex, MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, glm::vec4 color)
{
    if (cumulativeIndex < 1 || cumulativeIndex > 6)
    {
        return;
    }

    Model& model = fuseModels[cumulativeIndex - 1];

    setFuseModelColor(model, color);
    model.draw(shader, P, V, M, cameraPosition, lights);
}

glm::vec4 BombManager::getFuseBaseColor() const
{
    return glm::vec4(0.18f, 0.11f, 0.04f, 1.0f);
}

glm::vec4 BombManager::getFuseRedColor() const
{
    return glm::vec4(1.0f, 0.04f, 0.0f, 1.0f);
}

glm::vec4 BombManager::getFuseBlackColor() const
{
    return glm::vec4(0.01f, 0.01f, 0.01f, 1.0f);
}

std::vector<PointLight> BombManager::getLights() const
{
    std::vector<PointLight> result;

    for (const ExplosionLight& explosionLight : explosionLights)
    {
        float t = explosionLight.age / explosionLight.duration;
        float powerMultiplier;

        if (t < 0.18f)
        {
            powerMultiplier = t / 0.18f;
        }
        else
        {
            float fade = 1.0f - (t - 0.18f) / 0.82f;
            powerMultiplier = fade * fade;
        }

        if (powerMultiplier < 0.0f)
        {
            powerMultiplier = 0.0f;
        }

        PointLight light;
        light.position = explosionLight.position;
        light.color = glm::vec3(1.0f, 0.34f, 0.04f);
        light.power = explosionLight.maxPower * powerMultiplier;

        result.push_back(light);
    }

    return result;
}
