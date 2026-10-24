#include "CollisionSystem.h"

#include "Arena.h"

#include <glm/glm.hpp>

#include <cmath>

CollisionSystem::CollisionSystem()
{
    arena = nullptr;
}

void CollisionSystem::setArena(const Arena* arena)
{
    this->arena = arena;
}

bool CollisionSystem::isPlayerColliding(glm::vec3 position, float height, float radius) const
{
    glm::vec3 minPoint = glm::vec3(position.x - radius, position.y - height, position.z - radius);
    glm::vec3 maxPoint = glm::vec3(position.x + radius, position.y, position.z + radius);

    return isAabbCollidingWithBlocks(minPoint, maxPoint);
}

CollisionMoveResult CollisionSystem::movePlayer(glm::vec3 position, glm::vec3 velocity, float deltaTime, float height, float radius) const
{
    CollisionMoveResult result;

    result.position = position;
    result.onGround = false;
    result.hitX = false;
    result.hitY = false;
    result.hitZ = false;

    if (arena == nullptr)
    {
        result.position += velocity * deltaTime;
        return result;
    }

    float deltaX = velocity.x * deltaTime;
    float deltaY = velocity.y * deltaTime;
    float deltaZ = velocity.z * deltaTime;

    result.position = moveAxis(result.position, 0, deltaX, height, radius, result.hitX);
    result.position = moveAxis(result.position, 2, deltaZ, height, radius, result.hitZ);
    result.position = moveAxis(result.position, 1, deltaY, height, radius, result.hitY);

    if (result.hitY && velocity.y <= 0.0f)
    {
        result.onGround = true;
    }

    glm::vec3 groundCheckPosition = result.position;
    groundCheckPosition.y -= 0.04f;

    if (isPlayerColliding(groundCheckPosition, height, radius))
    {
        result.onGround = true;
    }

    return result;
}

glm::vec3 CollisionSystem::moveAxis(glm::vec3 position, int axis, float delta, float height, float radius, bool& hitCollision) const
{
    hitCollision = false;

    if (std::abs(delta) <= 0.000001f)
    {
        return position;
    }

    glm::vec3 start = position;
    glm::vec3 end = position;

    end[axis] += delta;

    if (!isPlayerColliding(end, height, radius))
    {
        return end;
    }

    hitCollision = true;

    glm::vec3 low = start;
    glm::vec3 high = end;

    for (int i = 0; i < 12; i++)
    {
        glm::vec3 middle = (low + high) * 0.5f;

        if (isPlayerColliding(middle, height, radius))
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

bool CollisionSystem::isAabbCollidingWithBlocks(glm::vec3 minPoint, glm::vec3 maxPoint) const
{
    if (arena == nullptr)
    {
        return false;
    }

    int minX = (int)std::floor(minPoint.x - 0.5f);
    int maxX = (int)std::floor(maxPoint.x + 0.5f);

    int minY = (int)std::floor(minPoint.y);
    int maxY = (int)std::floor(maxPoint.y);

    int minZ = (int)std::floor(minPoint.z - 0.5f);
    int maxZ = (int)std::floor(maxPoint.z + 0.5f);

    for (int x = minX; x <= maxX; x++)
    {
        for (int y = minY; y <= maxY; y++)
        {
            for (int z = minZ; z <= maxZ; z++)
            {
                glm::ivec3 blockPosition = glm::ivec3(x, y, z);

                if (!arena->isSolidAt(blockPosition))
                {
                    continue;
                }

                if (isBlockIntersectingAabb(blockPosition, minPoint, maxPoint))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool CollisionSystem::isBlockIntersectingAabb(glm::ivec3 blockPosition, glm::vec3 minPoint, glm::vec3 maxPoint) const
{
    const float epsilon = 0.0001f;

    glm::vec3 blockMin = glm::vec3((float)blockPosition.x - 0.5f, (float)blockPosition.y, (float)blockPosition.z - 0.5f);
    glm::vec3 blockMax = glm::vec3((float)blockPosition.x + 0.5f, (float)blockPosition.y + 1.0f, (float)blockPosition.z + 0.5f);

    bool overlapX = minPoint.x < blockMax.x - epsilon && maxPoint.x > blockMin.x + epsilon;
    bool overlapY = minPoint.y < blockMax.y - epsilon && maxPoint.y > blockMin.y + epsilon;
    bool overlapZ = minPoint.z < blockMax.z - epsilon && maxPoint.z > blockMin.z + epsilon;

    return overlapX && overlapY && overlapZ;
}
