#ifndef BOMBGAME_ARENA_H
#define BOMBGAME_ARENA_H

#include <glm/glm.hpp>

#include <vector>
#include <map>
#include <array>
#include <string>
#include <unordered_map>

#include "Block.h"
#include "LightTower.h"
#include "ArenaSeats.h"

#include "../graphics/Model.h"
#include "../graphics/MainShader.h"
#include "../graphics/ObjLoader.h"

struct StructureLight {
    glm::ivec3 sourceBlockPosition;
    PointLight light;
};

struct BlockSnapshot {
    glm::ivec3 position;
    BlockType type;
    glm::vec4 color;
};

class Arena {
public:
    Arena();

    void generate();
    void loadFromSnapshot(const std::vector<BlockSnapshot>& snapshot);
    std::vector<BlockSnapshot> createSnapshot() const;
    std::vector<glm::ivec3> consumeDestroyedBlocks();

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);
    void drawDebugLights(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

    bool isSolidAt(glm::ivec3 position) const;
    bool hasActiveBlockAt(glm::ivec3 position) const;
    bool tryGetBlockTypeAt(glm::ivec3 position, BlockType& outType) const;
    bool isBlockDestructibleAt(glm::ivec3 position) const;
    bool findRandomBombSpawnPosition(glm::vec3& outPosition, float bombRadius) const;

    const Block* findActiveBlockAt(glm::ivec3 position) const;

    void destroyBlockAt(glm::ivec3 position);
    void destroyBlocksAt(const std::vector<glm::ivec3>& positions);

    const std::vector<Block>& getBlocks() const;

    glm::vec3 getPlayerOneSpawn() const;
    glm::vec3 getPlayerTwoSpawn() const;
    glm::vec3 getPlayerOneFeetSpawn() const;
    glm::vec3 getPlayerTwoFeetSpawn() const;

    std::vector<PointLight> getLights() const;
    std::vector<PointLight> getStructureLights() const;

private:
    static const int SIZE = 50;
    static const int HALF_SIZE = SIZE / 2;
    static const int STRUCTURE_BASE_Y = 0;
    static const int SPAWN_PROTECTION_RADIUS = 4;

    std::vector<Block> blocks;
    std::unordered_map<long long, int> activeBlockIndicesByPosition;
    std::vector<StructureLight> structureLights;
    std::vector<glm::ivec3> recentlyDestroyedBlocks;
    bool resourcesLoaded;

    std::array<LightTower, 4> lightTowers;
    ArenaSeats seats;

    Model wallModel;
    Model colorBlockModel;

    std::map<BlockType, Model> blockModels;

    void loadResourcesIfNeeded();
    void rebuildAfterBlockListChanged();
    void addStructureLightForColorBlock(glm::ivec3 position, glm::vec4 color, float power);

    void loadAllBlockModels();
    void loadBlockModel(BlockType type, const std::string& textureFolder, const std::string& texturePrefix, bool useAoMap, bool useSpecularMap, bool useUvRandomRotation);
    void loadWallModelMaterial();
    void loadColorBlockModel();
    void setBlockTextures(Model& model, const std::string& textureFolder, const std::string& texturePrefix, bool useAoMap, bool useSpecularMap);

    void generateFloor();
    void generateWalls();
    void generateDestructibleLayers();
    void generateLightTowers();
    void setupLightTower(int index, glm::vec3 position, float rotationY, glm::vec3 lightOffset);

    void generateRandomStructures();
    void generateMetalWalls();
    void generateTrees();
    void generateSandMounds();
    void generateLamps();

    bool tryPlaceMetalWall();
    bool tryPlaceTree();
    bool tryPlaceSandMound();
    bool tryPlaceLamp();

    void placeMetalWall(int x, int z, bool alongX);
    void placeTree(int x, int z);
    void placeSandMound(int x, int z, int sizeX, int sizeZ, int maxHeight);
    void placeLamp(int x, int z);

    std::vector<glm::ivec3> getMetalWallPositions(int x, int z, bool alongX) const;
    std::vector<glm::ivec3> getTreePositions(int x, int z) const;
    std::vector<glm::ivec3> getSandMoundPositions(int x, int z, int sizeX, int sizeZ, int maxHeight) const;
    std::vector<glm::ivec3> getLampPositions(int x, int z) const;

    bool canPlaceStructure(const std::vector<glm::ivec3>& positions) const;
    bool isInsideArena(glm::ivec3 position) const;
    bool isProtectedSpawnPosition(glm::ivec3 position) const;

    long long makeBlockKey(glm::ivec3 position) const;

    void addBlock(int x, int y, int z, BlockType type);
    void addBlock(glm::ivec3 position, BlockType type);
    void addBlock(glm::ivec3 position, BlockType type, glm::vec4 color);

    void createWallMesh();
    MeshData createWallMeshData();

    void rebuildDestructibleInstances();

    void drawColorBlocks(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

    bool isWallBlock(const Block& block) const;
    bool isInstancedBlock(const Block& block) const;

    glm::vec3 randomLightColor() const;

    int randomInt(int min, int max) const;
    bool randomBool() const;
};

#endif
