#ifndef BOMBGAME_COLLISIONSYSTEM_H
#define BOMBGAME_COLLISIONSYSTEM_H

#include <glm/glm.hpp>

class Arena;

struct CollisionMoveResult {
    glm::vec3 position;

    bool onGround;

    bool hitX;
    bool hitY;
    bool hitZ;
};

class CollisionSystem {
public:
    CollisionSystem();

    void setArena(const Arena* arena);

    bool isPlayerColliding(glm::vec3 position, float height, float radius) const;

    CollisionMoveResult movePlayer(glm::vec3 position, glm::vec3 velocity, float deltaTime, float height, float radius) const;

private:
    const Arena* arena;

    bool isAabbCollidingWithBlocks(glm::vec3 minPoint, glm::vec3 maxPoint) const;

    bool isBlockIntersectingAabb(glm::ivec3 blockPosition, glm::vec3 minPoint, glm::vec3 maxPoint) const;

    glm::vec3 moveAxis(glm::vec3 position, int axis, float delta, float height, float radius, bool& hitCollision) const;
};

#endif
