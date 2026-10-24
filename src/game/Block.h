#ifndef BOMBGAME_BLOCK_H
#define BOMBGAME_BLOCK_H

#include <glm/glm.hpp>

enum class BlockType {
    Wall,
    Dirt,
    Grass,
    Wood,
    Leaves,
    Metal,
    Sand,
    Color
};

class Block {
public:
    Block();
    Block(glm::ivec3 position, BlockType type);

    glm::ivec3 getPosition() const;
    glm::vec3 getWorldPosition() const;

    BlockType getType() const;
    glm::vec4 getColor() const;

    bool isActive() const;
    bool isSolid() const;
    bool isDestructible() const;

    void setPosition(glm::ivec3 position);
    void setType(BlockType type);
    void setColor(glm::vec4 color);
    void setActive(bool active);

    void destroy();

    glm::mat4 getModelMatrix() const;

private:
    glm::ivec3 position;
    BlockType type;

    bool active;

    glm::vec4 color;
};

#endif
