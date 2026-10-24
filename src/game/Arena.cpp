#include "Arena.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <map>

Arena::Arena()
{
    resourcesLoaded = false;
}

void Arena::generate()
{
    static bool randomSeeded = false;

    if (!randomSeeded)
    {
        srand((unsigned int)time(nullptr));
        randomSeeded = true;
    }

    blocks.clear();
    activeBlockIndicesByPosition.clear();
    structureLights.clear();

    if (!resourcesLoaded)
    {
        blockModels.clear();
    }

    generateFloor();
    generateWalls();
    generateDestructibleLayers();

    generateRandomStructures();

    loadResourcesIfNeeded();
    rebuildAfterBlockListChanged();
}

void Arena::loadFromSnapshot(const std::vector<BlockSnapshot>& snapshot)
{
    blocks.clear();
    activeBlockIndicesByPosition.clear();
    structureLights.clear();
    recentlyDestroyedBlocks.clear();

    for (const BlockSnapshot& blockSnapshot : snapshot)
    {
        addBlock(blockSnapshot.position, blockSnapshot.type, blockSnapshot.color);

        if (blockSnapshot.type == BlockType::Color)
        {
            addStructureLightForColorBlock(blockSnapshot.position, blockSnapshot.color, 50.0f);
        }
    }

    loadResourcesIfNeeded();
    rebuildAfterBlockListChanged();
}

std::vector<BlockSnapshot> Arena::createSnapshot() const
{
    std::vector<BlockSnapshot> snapshot;

    for (const Block& block : blocks)
    {
        if (!block.isActive())
        {
            continue;
        }

        BlockSnapshot blockSnapshot;
        blockSnapshot.position = block.getPosition();
        blockSnapshot.type = block.getType();
        blockSnapshot.color = block.getColor();

        snapshot.push_back(blockSnapshot);
    }

    return snapshot;
}

std::vector<glm::ivec3> Arena::consumeDestroyedBlocks()
{
    std::vector<glm::ivec3> result = recentlyDestroyedBlocks;
    recentlyDestroyedBlocks.clear();
    return result;
}

void Arena::loadResourcesIfNeeded()
{
    if (resourcesLoaded)
    {
        return;
    }

    loadWallModelMaterial();
    loadAllBlockModels();
    loadColorBlockModel();
    seats.load();
    generateLightTowers();
    resourcesLoaded = true;
}

void Arena::rebuildAfterBlockListChanged()
{
    createWallMesh();
    seats.generate();
    rebuildDestructibleInstances();
}

void Arena::addStructureLightForColorBlock(glm::ivec3 position, glm::vec4 color, float power)
{
    PointLight light;
    light.position = glm::vec3((float)position.x + 0.5f, (float)position.y + 1.2f, (float)position.z + 0.5f);
    light.color = glm::vec3(color);
    light.power = power;

    StructureLight structureLight;
    structureLight.sourceBlockPosition = position;
    structureLight.light = light;

    structureLights.push_back(structureLight);
}

void Arena::loadAllBlockModels()
{
    loadBlockModel(BlockType::Dirt, "assets/textures/dirt", "dirt", true, false, true);
    loadBlockModel(BlockType::Grass, "assets/textures/grass", "grass", true, false, true);
    loadBlockModel(BlockType::Wood, "assets/textures/wood", "wood", true, false, false);
    loadBlockModel(BlockType::Leaves, "assets/textures/leaves", "leaves", false, false, true);
    loadBlockModel(BlockType::Metal, "assets/textures/metal", "metal", true, true, false);
    loadBlockModel(BlockType::Sand, "assets/textures/sand", "sand", true, true, true);
}

void Arena::loadBlockModel(BlockType type, const std::string& textureFolder, const std::string& texturePrefix, bool useAoMap, bool useSpecularMap, bool useUvRandomRotation)
{
    Model& model = blockModels[type];

    model.loadFromFile("assets/models/block.obj");

    setBlockTextures(model, textureFolder, texturePrefix, useAoMap, useSpecularMap);

    model.setUvRandomRotation(useUvRandomRotation);
    model.setColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    model.setHeightSettings(-0.025f, 16);

    if (type == BlockType::Metal)
    {
        model.setLightingSettings(0.16f, 0.55f, 96.0f);
    }
    else if (type == BlockType::Sand)
    {
        model.setLightingSettings(0.20f, 0.18f, 48.0f);
    }
    else if (type == BlockType::Leaves)
    {
        model.setLightingSettings(0.22f, 0.04f, 16.0f);
    }
    else
    {
        model.setLightingSettings(0.18f, 0.08f, 32.0f);
    }
}

void Arena::loadWallModelMaterial()
{
    setBlockTextures(wallModel, "assets/textures/wall", "wall", true, false);

    wallModel.setUvRandomRotation(false);
    wallModel.setColor(glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    wallModel.setHeightSettings(-0.03f, 16);
    wallModel.setLightingSettings(0.15f, 0.12f, 32.0f);
}

void Arena::loadColorBlockModel()
{
    colorBlockModel.loadFromFile("assets/models/block.obj");

    colorBlockModel.setUvRandomRotation(false);
    colorBlockModel.setColor(glm::vec4(1.0f));
    colorBlockModel.setLightingSettings(0.85f, 0.10f, 16.0f);
    colorBlockModel.setHeightSettings(0.0f, 1);
}

void Arena::setBlockTextures(Model& model, const std::string& textureFolder, const std::string& texturePrefix, bool useAoMap, bool useSpecularMap)
{
    model.setDiffuseTexture(textureFolder + "/" + texturePrefix + "_diffuse.png");
    model.setNormalTexture(textureFolder + "/" + texturePrefix + "_normal.png");
    model.setHeightTexture(textureFolder + "/" + texturePrefix + "_height.png");
    model.setRoughnessTexture(textureFolder + "/" + texturePrefix + "_rough.png");

    if (useAoMap)
    {
        model.setAoTexture(textureFolder + "/" + texturePrefix + "_ao.png");
    }

    if (useSpecularMap)
    {
        model.setSpecularTexture(textureFolder + "/" + texturePrefix + "_specular.png");
    }
}

void Arena::generateFloor()
{
    for (int x = -HALF_SIZE; x < HALF_SIZE; x++)
    {
        for (int z = -HALF_SIZE; z < HALF_SIZE; z++)
        {
            addBlock(x, -4, z, BlockType::Wall);
        }
    }
}

void Arena::generateWalls()
{
    for (int y = -3; y < 7; y++)
    {
        for (int x = -HALF_SIZE - 1; x <= HALF_SIZE; x++)
        {
            addBlock(x, y, -HALF_SIZE - 1, BlockType::Wall);
            addBlock(x, y, HALF_SIZE, BlockType::Wall);
        }

        for (int z = -HALF_SIZE; z < HALF_SIZE; z++)
        {
            addBlock(-HALF_SIZE - 1, y, z, BlockType::Wall);
            addBlock(HALF_SIZE, y, z, BlockType::Wall);
        }
    }
}

void Arena::generateDestructibleLayers()
{
    for (int x = -HALF_SIZE; x < HALF_SIZE; x++)
    {
        for (int z = -HALF_SIZE; z < HALF_SIZE; z++)
        {
            addBlock(x, -3, z, BlockType::Dirt);
            addBlock(x, -2, z, BlockType::Dirt);
            addBlock(x, -1, z, BlockType::Grass);
        }
    }
}

void Arena::generateLightTowers()
{
    setupLightTower(0, glm::vec3(-35.0f, 0.0f, -35.0f), -45.0f, glm::vec3(3.0f, 40.0f, 3.0f));
    setupLightTower(1, glm::vec3(35.0f, 0.0f, -35.0f), -135.0f, glm::vec3(-3.0f, 40.0f, 3.0f));
    setupLightTower(2, glm::vec3(-35.0f, 0.0f, 35.0f), 45.0f, glm::vec3(3.0f, 40.0f, -3.0f));
    setupLightTower(3, glm::vec3(35.0f, 0.0f, 35.0f), 135.0f, glm::vec3(-3.0f, 40.0f, -3.0f));
}

void Arena::setupLightTower(int index, glm::vec3 position, float rotationY, glm::vec3 lightOffset)
{
    lightTowers[index].load();

    lightTowers[index].setPosition(position);
    lightTowers[index].setRotationY(rotationY);
    lightTowers[index].setScale(0.05f);

    lightTowers[index].setLightColor(glm::vec3(1.0f, 0.92f, 0.75f));
    lightTowers[index].setLightPower(1500.0f);
    lightTowers[index].setLightOffset(lightOffset);
    lightTowers[index].setLightEnabled(true);
}

void Arena::generateRandomStructures()
{
    generateMetalWalls();
    generateTrees();
    generateSandMounds();
    generateLamps();
}

void Arena::generateMetalWalls()
{
    int targetCount = randomInt(3, 10);
    int placed = 0;
    int attempts = 0;

    while (placed < targetCount && attempts < 120)
    {
        if (tryPlaceMetalWall())
        {
            placed++;
        }

        attempts++;
    }
}

void Arena::generateTrees()
{
    int targetCount = randomInt(2, 10);
    int placed = 0;
    int attempts = 0;

    while (placed < targetCount && attempts < 150)
    {
        if (tryPlaceTree())
        {
            placed++;
        }

        attempts++;
    }
}

void Arena::generateSandMounds()
{
    int targetCount = randomInt(1, 5);
    int placed = 0;
    int attempts = 0;

    while (placed < targetCount && attempts < 100)
    {
        if (tryPlaceSandMound())
        {
            placed++;
        }

        attempts++;
    }
}

void Arena::generateLamps()
{
    int targetCount = randomInt(2, 5);
    int placed = 0;
    int attempts = 0;

    while (placed < targetCount && attempts < 80)
    {
        if (tryPlaceLamp())
        {
            placed++;
        }

        attempts++;
    }
}

bool Arena::tryPlaceMetalWall()
{
    int x = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);
    int z = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);
    bool alongX = randomBool();

    std::vector<glm::ivec3> positions = getMetalWallPositions(x, z, alongX);

    if (!canPlaceStructure(positions))
    {
        return false;
    }

    placeMetalWall(x, z, alongX);

    return true;
}

bool Arena::tryPlaceTree()
{
    int x = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);
    int z = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);

    std::vector<glm::ivec3> positions = getTreePositions(x, z);

    if (!canPlaceStructure(positions))
    {
        return false;
    }

    placeTree(x, z);

    return true;
}

bool Arena::tryPlaceSandMound()
{
    int sizeX = randomInt(1, 5);
    int sizeZ = randomInt(1, 5);
    int maxHeight = randomInt(1, 5);

    int x = randomInt(-HALF_SIZE + 2, HALF_SIZE - 2 - sizeX);
    int z = randomInt(-HALF_SIZE + 2, HALF_SIZE - 2 - sizeZ);

    std::vector<glm::ivec3> positions = getSandMoundPositions(x, z, sizeX, sizeZ, maxHeight);

    if (!canPlaceStructure(positions))
    {
        return false;
    }

    placeSandMound(x, z, sizeX, sizeZ, maxHeight);

    return true;
}

bool Arena::tryPlaceLamp()
{
    int x = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);
    int z = randomInt(-HALF_SIZE + 2, HALF_SIZE - 3);

    std::vector<glm::ivec3> positions = getLampPositions(x, z);

    if (!canPlaceStructure(positions))
    {
        return false;
    }

    placeLamp(x, z);

    return true;
}

void Arena::placeMetalWall(int x, int z, bool alongX)
{
    std::vector<glm::ivec3> positions = getMetalWallPositions(x, z, alongX);

    for (const glm::ivec3& position : positions)
    {
        addBlock(position, BlockType::Metal);
    }
}

void Arena::placeTree(int x, int z)
{
    for (int y = STRUCTURE_BASE_Y; y < STRUCTURE_BASE_Y + 4; y++)
    {
        addBlock(x, y, z, BlockType::Wood);
    }

    for (int y = STRUCTURE_BASE_Y + 3; y <= STRUCTURE_BASE_Y + 4; y++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            for (int dz = -1; dz <= 1; dz++)
            {
                bool isCenter = dx == 0 && dz == 0;
                bool isWoodLayer = y == STRUCTURE_BASE_Y + 3;

                if (isCenter && isWoodLayer)
                {
                    continue;
                }

                addBlock(x + dx, y, z + dz, BlockType::Leaves);
            }
        }
    }
}

void Arena::placeSandMound(int x, int z, int sizeX, int sizeZ, int maxHeight)
{
    std::vector<glm::ivec3> positions = getSandMoundPositions(x, z, sizeX, sizeZ, maxHeight);

    for (const glm::ivec3& position : positions)
    {
        addBlock(position, BlockType::Sand);
    }
}

void Arena::placeLamp(int x, int z)
{
    glm::vec3 lightColor = randomLightColor();

    addBlock(x, STRUCTURE_BASE_Y + 0, z, BlockType::Metal);
    addBlock(x, STRUCTURE_BASE_Y + 1, z, BlockType::Metal);
    addBlock(x, STRUCTURE_BASE_Y + 2, z, BlockType::Metal);

    glm::ivec3 colorBlockPosition = glm::ivec3(x, STRUCTURE_BASE_Y + 3, z);

    addBlock(colorBlockPosition, BlockType::Color, glm::vec4(lightColor, 1.0f));

    addStructureLightForColorBlock(colorBlockPosition, glm::vec4(lightColor, 1.0f), (float)randomInt(30, 70));
}

std::vector<glm::ivec3> Arena::getMetalWallPositions(int x, int z, bool alongX) const
{
    std::vector<glm::ivec3> positions;

    for (int y = STRUCTURE_BASE_Y; y < STRUCTURE_BASE_Y + 2; y++)
    {
        for (int i = 0; i < 3; i++)
        {
            if (alongX)
            {
                positions.push_back(glm::ivec3(x + i, y, z));
            }
            else
            {
                positions.push_back(glm::ivec3(x, y, z + i));
            }
        }
    }

    return positions;
}

std::vector<glm::ivec3> Arena::getTreePositions(int x, int z) const
{
    std::vector<glm::ivec3> positions;

    for (int y = STRUCTURE_BASE_Y; y < STRUCTURE_BASE_Y + 4; y++)
    {
        positions.push_back(glm::ivec3(x, y, z));
    }

    for (int y = STRUCTURE_BASE_Y + 3; y <= STRUCTURE_BASE_Y + 4; y++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            for (int dz = -1; dz <= 1; dz++)
            {
                bool isCenter = dx == 0 && dz == 0;
                bool isWoodLayer = y == STRUCTURE_BASE_Y + 3;

                if (isCenter && isWoodLayer)
                {
                    continue;
                }

                positions.push_back(glm::ivec3(x + dx, y, z + dz));
            }
        }
    }

    return positions;
}

std::vector<glm::ivec3> Arena::getSandMoundPositions(int x, int z, int sizeX, int sizeZ, int maxHeight) const
{
    std::vector<glm::ivec3> positions;

    sizeX = std::min(sizeX, 5);
    sizeZ = std::min(sizeZ, 5);
    maxHeight = std::min(maxHeight, 5);

    if (sizeX < 1)
    {
        sizeX = 1;
    }

    if (sizeZ < 1)
    {
        sizeZ = 1;
    }

    if (maxHeight < 1)
    {
        maxHeight = 1;
    }

    float centerX = (float)(sizeX - 1) * 0.5f;
    float centerZ = (float)(sizeZ - 1) * 0.5f;

    for (int dx = 0; dx < sizeX; dx++)
    {
        for (int dz = 0; dz < sizeZ; dz++)
        {
            float distanceX = std::abs((float)dx - centerX);
            float distanceZ = std::abs((float)dz - centerZ);

            int centerHeight = maxHeight - (int)(distanceX + distanceZ);
            int randomLoss = randomInt(0, 1);
            int height = centerHeight - randomLoss;

            if (height < 1)
            {
                height = 1;
            }

            if (height > maxHeight)
            {
                height = maxHeight;
            }

            for (int y = STRUCTURE_BASE_Y; y < STRUCTURE_BASE_Y + height; y++)
            {
                positions.push_back(glm::ivec3(x + dx, y, z + dz));
            }
        }
    }

    return positions;
}

std::vector<glm::ivec3> Arena::getLampPositions(int x, int z) const
{
    std::vector<glm::ivec3> positions;

    for (int y = STRUCTURE_BASE_Y; y <= STRUCTURE_BASE_Y + 3; y++)
    {
        positions.push_back(glm::ivec3(x, y, z));
    }

    return positions;
}

bool Arena::canPlaceStructure(const std::vector<glm::ivec3>& positions) const
{
    for (const glm::ivec3& position : positions)
    {
        if (!isInsideArena(position))
        {
            return false;
        }

        if (hasActiveBlockAt(position))
        {
            return false;
        }

        if (isProtectedSpawnPosition(position))
        {
            return false;
        }
    }

    return true;
}

bool Arena::isInsideArena(glm::ivec3 position) const
{
    if (position.x < -HALF_SIZE || position.x >= HALF_SIZE)
    {
        return false;
    }

    if (position.z < -HALF_SIZE || position.z >= HALF_SIZE)
    {
        return false;
    }

    if (position.y < STRUCTURE_BASE_Y || position.y > 6)
    {
        return false;
    }

    return true;
}

bool Arena::isProtectedSpawnPosition(glm::ivec3 position) const
{
    glm::ivec3 spawnA = glm::ivec3(-21, STRUCTURE_BASE_Y, -21);
    glm::ivec3 spawnB = glm::ivec3(21, STRUCTURE_BASE_Y, 21);

    bool nearSpawnA = std::abs(position.x - spawnA.x) <= SPAWN_PROTECTION_RADIUS && std::abs(position.z - spawnA.z) <= SPAWN_PROTECTION_RADIUS;
    bool nearSpawnB = std::abs(position.x - spawnB.x) <= SPAWN_PROTECTION_RADIUS && std::abs(position.z - spawnB.z) <= SPAWN_PROTECTION_RADIUS;

    return nearSpawnA || nearSpawnB;
}

void Arena::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    glm::mat4 M = glm::mat4(1.0f);

    wallModel.draw(shader, P, V, M, cameraPosition, lights);

    for (const auto& pair : blockModels)
    {
        const Model& model = pair.second;

        model.drawInstanced(shader, P, V, cameraPosition, lights);
    }

    drawColorBlocks(shader, P, V, cameraPosition, lights);

    seats.draw(shader, P, V, cameraPosition, lights);

    for (LightTower& tower : lightTowers)
    {
        tower.draw(shader, P, V, cameraPosition, lights);
    }
}

void Arena::drawDebugLights(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    for (LightTower& tower : lightTowers)
    {
        tower.drawDebugLight(shader, P, V, cameraPosition, lights);
    }
}

void Arena::drawColorBlocks(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    for (const Block& block : blocks)
    {
        if (!block.isActive())
        {
            continue;
        }

        if (block.getType() != BlockType::Color)
        {
            continue;
        }

        colorBlockModel.setColor(block.getColor());
        colorBlockModel.draw(shader, P, V, block.getModelMatrix(), cameraPosition, lights);
    }
}

bool Arena::isSolidAt(glm::ivec3 position) const
{
    const Block* block = findActiveBlockAt(position);

    if (block == nullptr)
    {
        return false;
    }

    return block->isSolid();
}

bool Arena::hasActiveBlockAt(glm::ivec3 position) const
{
    return findActiveBlockAt(position) != nullptr;
}

const Block* Arena::findActiveBlockAt(glm::ivec3 position) const
{
    auto iterator = activeBlockIndicesByPosition.find(makeBlockKey(position));

    if (iterator == activeBlockIndicesByPosition.end())
    {
        return nullptr;
    }

    int index = iterator->second;

    if (index < 0 || index >= (int)blocks.size())
    {
        return nullptr;
    }

    const Block& block = blocks[index];

    if (!block.isActive())
    {
        return nullptr;
    }

    if (block.getPosition() != position)
    {
        return nullptr;
    }

    return &block;
}

bool Arena::tryGetBlockTypeAt(glm::ivec3 position, BlockType& outType) const
{
    const Block* block = findActiveBlockAt(position);

    if (block == nullptr)
    {
        return false;
    }

    outType = block->getType();

    return true;
}

bool Arena::isBlockDestructibleAt(glm::ivec3 position) const
{
    const Block* block = findActiveBlockAt(position);

    if (block == nullptr)
    {
        return false;
    }

    return block->isDestructible();
}

bool Arena::findRandomBombSpawnPosition(glm::vec3& outPosition, float bombRadius) const
{
    const int attempts = 80;

    for (int attempt = 0; attempt < attempts; attempt++)
    {
        int x = randomInt(-HALF_SIZE + 1, HALF_SIZE - 2);
        int z = randomInt(-HALF_SIZE + 1, HALF_SIZE - 2);

        if (isProtectedSpawnPosition(glm::ivec3(x, STRUCTURE_BASE_Y, z)))
        {
            continue;
        }

        for (int y = STRUCTURE_BASE_Y; y <= 7; y++)
        {
            glm::ivec3 current = glm::ivec3(x, y, z);
            glm::ivec3 below = glm::ivec3(x, y - 1, z);

            if (hasActiveBlockAt(current))
            {
                continue;
            }

            if (!isSolidAt(below))
            {
                continue;
            }

            outPosition = glm::vec3((float)x, (float)y + bombRadius, (float)z);
            return true;
        }
    }

    return false;
}

void Arena::destroyBlockAt(glm::ivec3 position)
{
    std::vector<glm::ivec3> positions;
    positions.push_back(position);
    destroyBlocksAt(positions);
}

void Arena::destroyBlocksAt(const std::vector<glm::ivec3>& positions)
{
    bool changed = false;

    for (const glm::ivec3& position : positions)
    {
        auto iterator = activeBlockIndicesByPosition.find(makeBlockKey(position));

        if (iterator == activeBlockIndicesByPosition.end())
        {
            continue;
        }

        int index = iterator->second;

        if (index < 0 || index >= (int)blocks.size())
        {
            continue;
        }

        Block& block = blocks[index];

        if (!block.isActive())
        {
            continue;
        }

        if (!block.isDestructible())
        {
            continue;
        }

        block.destroy();
        recentlyDestroyedBlocks.push_back(position);
        changed = true;
    }

    if (changed)
    {
        rebuildDestructibleInstances();
    }
}

const std::vector<Block>& Arena::getBlocks() const
{
    return blocks;
}

glm::vec3 Arena::getPlayerOneSpawn() const
{
    return glm::vec3(-21.0f, 1.8f, -21.0f);
}

glm::vec3 Arena::getPlayerTwoSpawn() const
{
    return glm::vec3(21.0f, 1.8f, 21.0f);
}

glm::vec3 Arena::getPlayerOneFeetSpawn() const
{
    glm::vec3 spawn = getPlayerOneSpawn();
    spawn.y = 0.0f;
    return spawn;
}

glm::vec3 Arena::getPlayerTwoFeetSpawn() const
{
    glm::vec3 spawn = getPlayerTwoSpawn();
    spawn.y = 0.0f;
    return spawn;
}

std::vector<PointLight> Arena::getLights() const
{
    std::vector<PointLight> result;

    for (const LightTower& tower : lightTowers)
    {
        if (tower.isLightEnabled())
        {
            result.push_back(tower.getLight());
        }
    }

    std::vector<PointLight> structureLightList = getStructureLights();

    for (const PointLight& light : structureLightList)
    {
        result.push_back(light);
    }

    return result;
}

std::vector<PointLight> Arena::getStructureLights() const
{
    std::vector<PointLight> result;

    for (const StructureLight& structureLight : structureLights)
    {
        if (hasActiveBlockAt(structureLight.sourceBlockPosition))
        {
            result.push_back(structureLight.light);
        }
    }

    return result;
}

void Arena::addBlock(int x, int y, int z, BlockType type)
{
    addBlock(glm::ivec3(x, y, z), type);
}

void Arena::addBlock(glm::ivec3 position, BlockType type)
{
    Block block(position, type);

    blocks.push_back(block);
    activeBlockIndicesByPosition[makeBlockKey(position)] = (int)blocks.size() - 1;
}

void Arena::addBlock(glm::ivec3 position, BlockType type, glm::vec4 color)
{
    Block block(position, type);

    block.setColor(color);

    blocks.push_back(block);
    activeBlockIndicesByPosition[makeBlockKey(position)] = (int)blocks.size() - 1;
}

void Arena::createWallMesh()
{
    MeshData data = createWallMeshData();
    wallModel.createFromMeshData(data);
}

MeshData Arena::createWallMeshData()
{
    ModelData blockModelData = ObjLoader::load("assets/models/block.obj");

    MeshData result;
    result.name = "static_arena_wall";
    result.material = "wall";

    for (const Block& block : blocks)
    {
        if (!isWallBlock(block))
        {
            continue;
        }

        glm::mat4 M = block.getModelMatrix();
        glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(M)));

        for (const MeshData& meshData : blockModelData.meshes)
        {
            for (Vertex vertex : meshData.vertices)
            {
                vertex.position = M * vertex.position;
                vertex.normal = glm::vec4(glm::normalize(normalMatrix * glm::vec3(vertex.normal)), 0.0f);
                vertex.tangent = glm::vec4(glm::normalize(normalMatrix * glm::vec3(vertex.tangent)), vertex.tangent.w);

                result.vertices.push_back(vertex);
            }
        }
    }

    return result;
}

void Arena::rebuildDestructibleInstances()
{
    std::map<BlockType, std::vector<glm::mat4>> matricesByType;

    for (const Block& block : blocks)
    {
        if (!isInstancedBlock(block))
        {
            continue;
        }

        matricesByType[block.getType()].push_back(block.getModelMatrix());
    }

    for (auto& pair : blockModels)
    {
        BlockType type = pair.first;
        Model& model = pair.second;

        auto iterator = matricesByType.find(type);

        if (iterator != matricesByType.end())
        {
            model.setInstances(iterator->second);
        }
        else
        {
            model.clearInstances();
        }
    }
}

bool Arena::isWallBlock(const Block& block) const
{
    return block.isActive() && block.getType() == BlockType::Wall;
}

bool Arena::isInstancedBlock(const Block& block) const
{
    if (!block.isActive())
    {
        return false;
    }

    if (block.getType() == BlockType::Wall)
    {
        return false;
    }

    if (block.getType() == BlockType::Color)
    {
        return false;
    }

    return true;
}

long long Arena::makeBlockKey(glm::ivec3 position) const
{
    const long long offset = 1048576LL;

    long long x = (long long)position.x + offset;
    long long y = (long long)position.y + offset;
    long long z = (long long)position.z + offset;

    return (x << 42) | (y << 21) | z;
}

glm::vec3 Arena::randomLightColor() const
{
    int colorId = randomInt(0, 5);

    if (colorId == 0)
    {
        return glm::vec3(1.0f, 0.65f, 0.55f);
    }

    if (colorId == 1)
    {
        return glm::vec3(0.55f, 0.70f, 1.0f);
    }

    if (colorId == 2)
    {
        return glm::vec3(0.60f, 1.0f, 0.70f);
    }

    if (colorId == 3)
    {
        return glm::vec3(1.0f, 0.90f, 0.55f);
    }

    if (colorId == 4)
    {
        return glm::vec3(0.85f, 0.60f, 1.0f);
    }

    return glm::vec3(1.0f, 0.92f, 0.75f);
}

int Arena::randomInt(int min, int max) const
{
    if (max <= min)
    {
        return min;
    }

    return min + rand() % (max - min + 1);
}

bool Arena::randomBool() const
{
    return randomInt(0, 1) == 1;
}
