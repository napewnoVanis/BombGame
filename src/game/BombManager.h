#ifndef BOMBGAME_BOMBMANAGER_H
#define BOMBGAME_BOMBMANAGER_H

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <vector>

#include "Arena.h"
#include "Bomb.h"
#include "Player.h"
#include "../graphics/Model.h"
#include "../graphics/MainShader.h"

class Bot;

struct BombSnapshot {
    int32_t state;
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

struct MultiplayerCharacterState {
    glm::vec3 headPosition;
    glm::vec3 feetPosition;
    glm::vec3 velocity;
    glm::vec3 forward;
    float height;
    float radius;
    bool alive;
};

class BombManager {
public:
    BombManager();

    void load();
    void reset();
    void update(float deltaTime, Arena& arena, Player& player, Bot& bot);
    void updateMultiplayerHost(float deltaTime, Arena& arena, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit);
    void updateClientVisuals(float deltaTime);
    void handleMultiplayerAction(int holderId, glm::vec3 headPosition, float height, glm::vec3 forward, glm::vec3 inheritedVelocity);
    std::vector<BombSnapshot> createSnapshot() const;
    void applySnapshot(const std::vector<BombSnapshot>& snapshot);
    void addExplosionVisual(glm::vec3 position);
    std::vector<glm::vec3> consumeExplosionEvents();
    bool hasPlayerBeenHit() const;
    void clearPlayerHit();

    bool isBombHeldBy(int holderId) const;
    float getHeldBombFuseRemaining(int holderId) const;
    bool tryPickupNearestBomb(int holderId, glm::vec3 holderPosition, float holderHeight, float pickupRange, float verticalRange);
    bool throwHeldBombFrom(int holderId, glm::vec3 throwPosition, glm::vec3 direction, glm::vec3 inheritedVelocity);
    bool findNearestPickupBombPosition(glm::vec3 position, float maxDistance, glm::vec3& outPosition) const;
    bool findDangerousBombPosition(glm::vec3 position, float extraRadius, float fuseThreshold, glm::vec3& outPosition) const;
    void setHeldBombPosition(int holderId, glm::vec3 position);
    float getExplosionRadius() const;

    void drawWorldBombs(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);
    void drawWorldBombsExceptHolder(int localHolderId, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);
    void drawFirstPersonHeldBomb(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);
    void drawFirstPersonHeldBombForHolder(int holderId, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

    std::vector<PointLight> getLights() const;

private:
    std::vector<Bomb> bombs;
    std::vector<ExplosionLight> explosionLights;
    std::vector<glm::vec3> pendingExplosionEvents;

    Model bombBodyModel;
    std::array<Model, 6> fuseModels;

    float spawnTimer;
    float spawnInterval;
    float pickupLifetime;
    float fuseDuration;
    float bombRadius;
    float bombScale;
    float firstPersonBombScale;
    float explosionRadius;
    float throwPower;
    float throwUpBoost;
    float playerVelocityThrowFactor;
    float gravity;
    float bounceFactor;
    float groundDamping;
    float minStopSpeed;
    float pickupDistance;
    float pickupVerticalDistance;
    int maxResistance;
    int maxWorldBombs;
    int physicsSubsteps;
    bool playerHit;

    void setupBombModel(Model& model);
    void setupFuseModel(Model& model, glm::vec4 color);
    void setFuseModelColor(Model& model, glm::vec4 color);

    void updateSpawning(float deltaTime, Arena& arena);
    void updateBombs(float deltaTime, Arena& arena, Player& player, Bot& bot);
    void updateMultiplayerBombs(float deltaTime, Arena& arena, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit);
    void updateExplosionLights(float deltaTime);
    void handlePlayerAction(Player& player);

    void spawnWorldBomb(Arena& arena);
    bool canSpawnAnotherWorldBomb() const;

    Bomb* getHeldBomb(int holderId);
    Bomb* findPickupBomb(const Player& player);

    void pickupBomb(Bomb& bomb, int holderId);
    void throwHeldBomb(Bomb& bomb, Player& player);
    void explodeBomb(Arena& arena, Bomb& bomb, Player& player, Bot& bot);
    void explodeBombMultiplayer(Arena& arena, Bomb& bomb, Player& hostPlayer, const MultiplayerCharacterState& clientState, bool& hostHit, bool& clientHit);

    void updateHeldBomb(Bomb& bomb, Player& player);
    void updateThrownBomb(Bomb& bomb, float deltaTime, const Arena& arena);
    bool canExplosionHitCharacter(const Arena& arena, glm::vec3 center, glm::vec3 feetPosition, float height, float radius) const;
    bool isExplosionBlockedToPoint(const Arena& arena, glm::vec3 start, glm::vec3 end) const;
    int getCharacterExplosionResistance(BlockType type) const;
    glm::ivec3 worldToBlock(glm::vec3 position) const;
    bool containsBlock(const std::vector<glm::ivec3>& blocks, glm::ivec3 position) const;
    void dropHeldBombFrom(int holderId, glm::vec3 position);

    glm::vec3 moveBombAxis(const Arena& arena, glm::vec3 position, int axis, float delta, bool& hitCollision) const;
    bool isBombColliding(const Arena& arena, glm::vec3 position) const;
    bool isSphereIntersectingBlock(glm::vec3 spherePosition, glm::ivec3 blockPosition) const;

    void drawBomb(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, float fuseProgress, bool fuseActive);
    void drawFuse(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, float fuseProgress, bool fuseActive);
    void drawFuseCumulativeModel(int cumulativeIndex, MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::mat4 M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights, glm::vec4 color);
    glm::vec4 getFuseBaseColor() const;
    glm::vec4 getFuseRedColor() const;
    glm::vec4 getFuseBlackColor() const;
};

#endif
