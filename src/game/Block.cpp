#include "Block.h"

#include <glm/gtc/matrix_transform.hpp>

Block::Block()
{
    position = glm::ivec3(0, 0, 0);
    type = BlockType::Wall;

    active = true;
    color = glm::vec4(1.0f);
}

Block::Block(glm::ivec3 position, BlockType type)
{
    this->position = position;
    this->type = type;

    active = true;
    color = glm::vec4(1.0f);
}

glm::ivec3 Block::getPosition() const
{
    return position;
}

glm::vec3 Block::getWorldPosition() const
{
    return glm::vec3((float)position.x, (float)position.y, (float)position.z);
}

BlockType Block::getType() const
{
    return type;
}

glm::vec4 Block::getColor() const
{
    return color;
}

bool Block::isActive() const
{
    return active;
}

bool Block::isSolid() const
{
    return active;
}

bool Block::isDestructible() const
{
    if (!active)
    {
        return false;
    }

    return type != BlockType::Wall;
}

void Block::setPosition(glm::ivec3 position)
{
    this->position = position;
}

void Block::setType(BlockType type)
{
    this->type = type;
}

void Block::setColor(glm::vec4 color)
{
    this->color = color;
}

void Block::setActive(bool active)
{
    this->active = active;
}

void Block::destroy()
{
    if (isDestructible())
    {
        active = false;
    }
}

glm::mat4 Block::getModelMatrix() const
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, getWorldPosition());

    return M;
}
