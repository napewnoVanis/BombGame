#ifndef BOMBGAME_NETWORKGAMEMANAGER_H
#define BOMBGAME_NETWORKGAMEMANAGER_H

#include "NetworkPacket.h"
#include "EOSP2PTransport.h"
#include "EOSLobbyManager.h"
#include "RemotePlayer.h"

#include "../game/Arena.h"
#include "../game/BombManager.h"
#include "../game/Player.h"
#include "../game/CollisionSystem.h"

#include <cstddef>
#include <string>
#include <vector>

enum class MultiplayerRole {
    None,
    Host,
    Client
};

class NetworkGameManager {
public:
    NetworkGameManager();

    void initialize(EOSP2PTransport* transport, EOSLobbyManager* lobbyManager);
    void reset();

    void beginHostLobby();
    void beginClientLobby();
    bool shouldStartHostMatch() const;
    void startHostMatch(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);
    void update(float deltaTime, Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);

    bool isMatchStarted() const;
    bool consumeMatchStartedEvent();
    bool consumeGameOverEvent(std::string& winnerText);
    bool shouldLeaveLobby() const;
    void markLobbyLeft();
    MultiplayerRole getRole() const;
    int getLocalPlayerId() const;
    bool isSendingArenaSnapshot() const;
    bool isWaitingForArenaSnapshot() const;
    bool isReceivingArenaSnapshot() const;
    bool isP2PHandshakeComplete() const;

private:
    EOSP2PTransport* transport;
    EOSLobbyManager* lobbyManager;

    MultiplayerRole role;
    bool matchStarted;
    bool matchStartedEvent;
    bool gameOverEvent;
    bool gameOverSent;
    bool waitingForArenaSnapshot;
    bool receivingArenaSnapshot;
    bool arenaSnapshotSendActive;
    bool arenaSnapshotBeginSent;
    bool arenaSnapshotEndSent;
    bool arenaSnapshotAckReceived;
    bool p2pHandshakeComplete;
    bool leaveLobbyRequested;
    std::string gameOverWinner;

    float sendTimer;
    float leaveLobbyTimer;
    float arenaSnapshotResendTimer;
    float handshakeTimer;
    int expectedArenaBlocks;
    size_t arenaSnapshotSendIndex;
    std::vector<BlockSnapshot> incomingArenaSnapshot;
    std::vector<BlockSnapshot> outgoingArenaSnapshot;

    MultiplayerCharacterState lastClientState;

    void processPackets(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);
    void processClientState(PacketReader& reader, RemotePlayer& remotePlayer, BombManager& bombManager);
    void processWorldState(PacketReader& reader, BombManager& bombManager, RemotePlayer& remotePlayer);
    void processArenaSnapshotBegin(PacketReader& reader);
    void processArenaSnapshotChunk(PacketReader& reader);
    void processArenaSnapshotEnd(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);
    void processBlockDestroyed(PacketReader& reader, Arena& arena);
    void processGameOver(PacketReader& reader);
    void processArenaSnapshotAck();
    void processExplosionEvent(PacketReader& reader, BombManager& bombManager);
    void processHandshake();

    void updateHost(float deltaTime, Arena& arena, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);
    void updateClient(float deltaTime, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);

    void beginArenaSnapshotSend(const std::vector<BlockSnapshot>& snapshot);
    void updateArenaSnapshotSend();
    void updateArenaSnapshotResend(float deltaTime);
    void sendArenaSnapshotAck();
    void updateHandshake(float deltaTime);
    void sendHandshake(bool force);
    void sendClientState(Player& player, bool actionPressed);
    void sendWorldState(Player& player, BombManager& bombManager, RemotePlayer& remotePlayer);
    void sendDestroyedBlocks(const std::vector<glm::ivec3>& destroyedBlocks);
    void sendGameOver(const std::string& winnerText);
    void sendExplosionEvents(BombManager& bombManager);

    void writeBlockSnapshot(PacketWriter& writer, const BlockSnapshot& blockSnapshot);
    bool readBlockSnapshot(PacketReader& reader, BlockSnapshot& blockSnapshot);
    void writeBombSnapshot(PacketWriter& writer, const BombSnapshot& bombSnapshot);
    bool readBombSnapshot(PacketReader& reader, BombSnapshot& bombSnapshot);
    float getPlayerRotationY(Player& player) const;
    MultiplayerCharacterState createHostState(Player& player) const;
};

#endif
