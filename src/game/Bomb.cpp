#include "Bomb.h"

Bomb::Bomb()
{
    state = BombState::WorldPickup;
    position = glm::vec3(0.0f);
    velocity = glm::vec3(0.0f);
    radius = 0.25f;
    pickupLifeRemaining = 0.0f;
    fuseRemaining = 0.0f;
    fuseDuration = 0.0f;
    fuseStarted = false;
    holderId = -1;
    lastHolderId = -1;
    holderIgnoreTimer = 0.0f;
}

Bomb Bomb::createWorldPickup(glm::vec3 position, float radius, float pickupLifetime, float fuseDuration)
{
    Bomb bomb;

    bomb.state = BombState::WorldPickup;
    bomb.position = position;
    bomb.velocity = glm::vec3(0.0f);
    bomb.radius = radius;
    bomb.pickupLifeRemaining = pickupLifetime;
    bomb.fuseRemaining = fuseDuration;
    bomb.fuseDuration = fuseDuration;
    bomb.fuseStarted = false;
    bomb.holderId = -1;
    bomb.lastHolderId = -1;
    bomb.holderIgnoreTimer = 0.0f;

    return bomb;
}

bool Bomb::isFuseActive() const
{
    return fuseStarted;
}

bool Bomb::isHeldBy(int playerId) const
{
    return state == BombState::Held && holderId == playerId;
}

bool Bomb::canBePickedUp() const
{
    return state == BombState::WorldPickup || state == BombState::Thrown;
}

float Bomb::getFuseProgress() const
{
    if (!fuseStarted || fuseDuration <= 0.0001f)
    {
        return 0.0f;
    }

    float progress = 1.0f - fuseRemaining / fuseDuration;

    if (progress < 0.0f)
    {
        return 0.0f;
    }

    if (progress > 1.0f)
    {
        return 1.0f;
    }

    return progress;
}
