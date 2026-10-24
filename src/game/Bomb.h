#ifndef BOMBGAME_BOMB_H
#define BOMBGAME_BOMB_H

#include <glm/glm.hpp>

#include "../graphics/MainShader.h"

enum class BombState {
    WorldPickup,
    Held,
    Thrown
};

struct ExplosionLight {
    glm::vec3 position;
    float age;
    float duration;
    float maxPower;
};

class Bomb {
public:
    Bomb();

    static Bomb createWorldPickup(glm::vec3 position, float radius, float pickupLifetime, float fuseDuration);

    bool isFuseActive() const;
    bool isHeldBy(int playerId) const;
    bool canBePickedUp() const;
    float getFuseProgress() const;

    BombState state;
    glm::vec3 position;
    glm::vec3 velocity;

    float radius;
    float pickupLifeRemaining;
    float fuseRemaining;
    float fuseDuration;

    bool fuseStarted;
    int holderId;
    int lastHolderId;
    float holderIgnoreTimer;
};

#endif
