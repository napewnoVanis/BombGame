#ifndef BOMBGAME_EXPLOSIONSYSTEM_H
#define BOMBGAME_EXPLOSIONSYSTEM_H

#include <glm/glm.hpp>

#include <vector>

#include "Arena.h"

class ExplosionSystem {
public:
    static std::vector<glm::ivec3> calculateAffectedBlocks(const Arena& arena, glm::vec3 center, float radius, int maxResistance);
    static void applyExplosion(Arena& arena, glm::vec3 center, float radius, int maxResistance);

private:
    static bool canReachBlock(const Arena& arena, glm::vec3 center, glm::ivec3 targetBlock, int maxResistance);
    static bool isBlockInsideExplosionRadius(glm::vec3 center, float radius, glm::ivec3 blockPosition);

    static std::vector<glm::ivec3> getBlocksOnLine(glm::vec3 start, glm::vec3 end, glm::ivec3 targetBlock);

    static glm::ivec3 worldToBlock(glm::vec3 position);
    static glm::vec3 getBlockCenter(glm::ivec3 blockPosition);

    static int getBlockResistance(BlockType type);
    static bool containsBlock(const std::vector<glm::ivec3>& blocks, glm::ivec3 blockPosition);
};

#endif
