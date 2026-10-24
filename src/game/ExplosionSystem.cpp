#include "ExplosionSystem.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

std::vector<glm::ivec3> ExplosionSystem::calculateAffectedBlocks(const Arena& arena, glm::vec3 center, float radius, int maxResistance)
{
    std::vector<glm::ivec3> result;
    const std::vector<Block>& blocks = arena.getBlocks();

    for (const Block& block : blocks)
    {
        if (!block.isActive())
        {
            continue;
        }

        glm::ivec3 blockPosition = block.getPosition();

        if (!isBlockInsideExplosionRadius(center, radius, blockPosition))
        {
            continue;
        }

        if (!canReachBlock(arena, center, blockPosition, maxResistance))
        {
            continue;
        }

        if (block.isDestructible())
        {
            result.push_back(blockPosition);
        }
    }

    return result;
}

void ExplosionSystem::applyExplosion(Arena& arena, glm::vec3 center, float radius, int maxResistance)
{
    std::vector<glm::ivec3> blocks = calculateAffectedBlocks(arena, center, radius, maxResistance);
    arena.destroyBlocksAt(blocks);
}

bool ExplosionSystem::canReachBlock(const Arena& arena, glm::vec3 center, glm::ivec3 targetBlock, int maxResistance)
{
    glm::vec3 targetCenter = getBlockCenter(targetBlock);
    std::vector<glm::ivec3> path = getBlocksOnLine(center, targetCenter, targetBlock);
    int resistance = 0;

    for (const glm::ivec3& blockPosition : path)
    {
        BlockType type;

        if (!arena.tryGetBlockTypeAt(blockPosition, type))
        {
            continue;
        }

        if (type == BlockType::Wall)
        {
            return false;
        }

        resistance += getBlockResistance(type);

        if (resistance > maxResistance)
        {
            return false;
        }
    }

    return true;
}

bool ExplosionSystem::isBlockInsideExplosionRadius(glm::vec3 center, float radius, glm::ivec3 blockPosition)
{
    glm::vec3 blockMin = glm::vec3((float)blockPosition.x - 0.5f, (float)blockPosition.y, (float)blockPosition.z - 0.5f);
    glm::vec3 blockMax = glm::vec3((float)blockPosition.x + 0.5f, (float)blockPosition.y + 1.0f, (float)blockPosition.z + 0.5f);

    float closestX = std::clamp(center.x, blockMin.x, blockMax.x);
    float closestY = std::clamp(center.y, blockMin.y, blockMax.y);
    float closestZ = std::clamp(center.z, blockMin.z, blockMax.z);

    glm::vec3 closestPoint = glm::vec3(closestX, closestY, closestZ);
    float distance = glm::length(center - closestPoint);

    return distance <= radius;
}

std::vector<glm::ivec3> ExplosionSystem::getBlocksOnLine(glm::vec3 start, glm::vec3 end, glm::ivec3 targetBlock)
{
    std::vector<glm::ivec3> result;
    float distance = glm::length(end - start);
    int steps = (int)std::ceil(distance * 16.0f);

    if (steps < 1)
    {
        steps = 1;
    }

    for (int i = 1; i <= steps; i++)
    {
        float t = (float)i / (float)steps;
        glm::vec3 point = start + (end - start) * t;
        glm::ivec3 blockPosition = worldToBlock(point);

        if (!containsBlock(result, blockPosition))
        {
            result.push_back(blockPosition);
        }
    }

    if (!containsBlock(result, targetBlock))
    {
        result.push_back(targetBlock);
    }

    return result;
}

glm::ivec3 ExplosionSystem::worldToBlock(glm::vec3 position)
{
    return glm::ivec3((int)std::floor(position.x + 0.5f), (int)std::floor(position.y), (int)std::floor(position.z + 0.5f));
}

glm::vec3 ExplosionSystem::getBlockCenter(glm::ivec3 blockPosition)
{
    return glm::vec3((float)blockPosition.x, (float)blockPosition.y + 0.5f, (float)blockPosition.z);
}

int ExplosionSystem::getBlockResistance(BlockType type)
{
    if (type == BlockType::Wall)
    {
        return 1000000;
    }

    if (type == BlockType::Metal || type == BlockType::Wood || type == BlockType::Color)
    {
        return 3;
    }

    return 1;
}

bool ExplosionSystem::containsBlock(const std::vector<glm::ivec3>& blocks, glm::ivec3 blockPosition)
{
    for (const glm::ivec3& block : blocks)
    {
        if (block == blockPosition)
        {
            return true;
        }
    }

    return false;
}
