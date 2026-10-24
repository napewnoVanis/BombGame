#include "NetworkGameManager.h"

#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>

#include "../core/Input.h"

namespace {
    const float SEND_INTERVAL = 1.0f / 30.0f;
    const int ARENA_BLOCKS_PER_PACKET = 24;
    const int ARENA_SNAPSHOT_CHUNKS_PER_UPDATE = 3;
    const int DESTROYED_BLOCKS_PER_PACKET = 40;
}

NetworkGameManager::NetworkGameManager()
{
    transport = nullptr;
    lobbyManager = nullptr;
    reset();
}

void NetworkGameManager::initialize(EOSP2PTransport* transport, EOSLobbyManager* lobbyManager)
{
    this->transport = transport;
    this->lobbyManager = lobbyManager;
}

void NetworkGameManager::reset()
{
    role = MultiplayerRole::None;
    matchStarted = false;
    matchStartedEvent = false;
    gameOverEvent = false;
    gameOverSent = false;
    waitingForArenaSnapshot = false;
    receivingArenaSnapshot = false;
    arenaSnapshotSendActive = false;
    arenaSnapshotBeginSent = false;
    arenaSnapshotEndSent = false;
    arenaSnapshotAckReceived = false;
    p2pHandshakeComplete = false;
    leaveLobbyRequested = false;
    gameOverWinner = "";
    sendTimer = 0.0f;
    leaveLobbyTimer = 0.0f;
    arenaSnapshotResendTimer = 0.0f;
    handshakeTimer = 0.0f;
    expectedArenaBlocks = 0;
    arenaSnapshotSendIndex = 0;
    incomingArenaSnapshot.clear();
    outgoingArenaSnapshot.clear();

    lastClientState.headPosition = glm::vec3(21.0f, 1.8f, 21.0f);
    lastClientState.feetPosition = glm::vec3(21.0f, 0.0f, 21.0f);
    lastClientState.velocity = glm::vec3(0.0f);
    lastClientState.forward = glm::vec3(-1.0f, 0.0f, -1.0f);
    lastClientState.height = 1.8f;
    lastClientState.radius = 0.32f;
    lastClientState.alive = true;
}

void NetworkGameManager::beginHostLobby()
{
    reset();
    role = MultiplayerRole::Host;
}

void NetworkGameManager::beginClientLobby()
{
    reset();
    role = MultiplayerRole::Client;
    waitingForArenaSnapshot = true;
}

bool NetworkGameManager::shouldStartHostMatch() const
{
    return role == MultiplayerRole::Host && !matchStarted && lobbyManager != nullptr && lobbyManager->isInLobby() && lobbyManager->hasRemoteUser() && p2pHandshakeComplete;
}

void NetworkGameManager::startHostMatch(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    if (role != MultiplayerRole::Host || transport == nullptr || lobbyManager == nullptr || !lobbyManager->hasRemoteUser())
    {
        return;
    }

    transport->setRemoteUser(lobbyManager->getRemoteUserId());

    arena.generate();
    collisionSystem.setArena(&arena);
    player.setPosition(arena.getPlayerOneSpawn());
    player.resetView();
    bombManager.reset();

    remotePlayer.load("assets/textures/player/team2.png");
    remotePlayer.reset(arena.getPlayerTwoFeetSpawn());

    lastClientState.headPosition = arena.getPlayerTwoSpawn();
    lastClientState.feetPosition = arena.getPlayerTwoFeetSpawn();
    lastClientState.velocity = glm::vec3(0.0f);
    lastClientState.forward = glm::normalize(arena.getPlayerOneFeetSpawn() - arena.getPlayerTwoFeetSpawn());
    lastClientState.height = 1.8f;
    lastClientState.radius = 0.32f;
    lastClientState.alive = true;

    beginArenaSnapshotSend(arena.createSnapshot());

    matchStarted = true;
    matchStartedEvent = true;
    sendTimer = 0.0f;

}

void NetworkGameManager::update(float deltaTime, Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    if (transport == nullptr || lobbyManager == nullptr)
    {
        return;
    }

    if (lobbyManager->hasRemoteUser())
    {
        transport->setRemoteUser(lobbyManager->getRemoteUserId());
    }

    transport->update();
    processPackets(arena, collisionSystem, player, bombManager, remotePlayer);

    if (role != MultiplayerRole::None && lobbyManager->isInLobby() && lobbyManager->hasRemoteUser() && !gameOverSent)
    {
        updateHandshake(deltaTime);
    }

    if (role == MultiplayerRole::Host && arenaSnapshotSendActive)
    {
        updateArenaSnapshotSend();
    }

    if (role == MultiplayerRole::Host && matchStarted && !arenaSnapshotAckReceived)
    {
        updateArenaSnapshotResend(deltaTime);
    }

    if (leaveLobbyTimer > 0.0f)
    {
        leaveLobbyTimer -= deltaTime;

        if (leaveLobbyTimer <= 0.0f)
        {
            leaveLobbyRequested = true;
        }
    }

    if (!matchStarted || gameOverSent)
    {
        return;
    }

    if (role == MultiplayerRole::Host)
    {
        updateHost(deltaTime, arena, player, bombManager, remotePlayer);
    }
    else if (role == MultiplayerRole::Client)
    {
        updateClient(deltaTime, player, bombManager, remotePlayer);
    }
}

bool NetworkGameManager::isMatchStarted() const
{
    return matchStarted;
}

bool NetworkGameManager::consumeMatchStartedEvent()
{
    if (!matchStartedEvent)
    {
        return false;
    }

    matchStartedEvent = false;
    return true;
}

bool NetworkGameManager::consumeGameOverEvent(std::string& winnerText)
{
    if (!gameOverEvent)
    {
        return false;
    }

    winnerText = gameOverWinner;
    gameOverEvent = false;
    return true;
}

bool NetworkGameManager::shouldLeaveLobby() const
{
    return leaveLobbyRequested;
}

void NetworkGameManager::markLobbyLeft()
{
    leaveLobbyRequested = false;
    leaveLobbyTimer = 0.0f;
}

MultiplayerRole NetworkGameManager::getRole() const
{
    return role;
}

int NetworkGameManager::getLocalPlayerId() const
{
    if (role == MultiplayerRole::Client)
    {
        return 1;
    }

    return 0;
}

bool NetworkGameManager::isSendingArenaSnapshot() const
{
    return arenaSnapshotSendActive;
}

bool NetworkGameManager::isWaitingForArenaSnapshot() const
{
    return waitingForArenaSnapshot || receivingArenaSnapshot;
}

bool NetworkGameManager::isReceivingArenaSnapshot() const
{
    return receivingArenaSnapshot;
}

bool NetworkGameManager::isP2PHandshakeComplete() const
{
    return p2pHandshakeComplete;
}

void NetworkGameManager::processPackets(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    std::vector<uint8_t> data;

    while (transport->pollPacket(data))
    {
        PacketReader reader(data);
        NetworkPacketType type;

        if (!reader.readPacketType(type))
        {
            continue;
        }

        if (type == NetworkPacketType::ClientState && role == MultiplayerRole::Host)
        {
            processClientState(reader, remotePlayer, bombManager);
        }
        else if (type == NetworkPacketType::WorldState && role == MultiplayerRole::Client)
        {
            processWorldState(reader, bombManager, remotePlayer);
        }
        else if (type == NetworkPacketType::ArenaSnapshotBegin && role == MultiplayerRole::Client)
        {
            processArenaSnapshotBegin(reader);
        }
        else if (type == NetworkPacketType::ArenaSnapshotChunk && role == MultiplayerRole::Client)
        {
            processArenaSnapshotChunk(reader);
        }
        else if (type == NetworkPacketType::ArenaSnapshotEnd && role == MultiplayerRole::Client)
        {
            processArenaSnapshotEnd(arena, collisionSystem, player, bombManager, remotePlayer);
        }
        else if (type == NetworkPacketType::BlockDestroyed && role == MultiplayerRole::Client)
        {
            processBlockDestroyed(reader, arena);
        }
        else if (type == NetworkPacketType::GameOver)
        {
            processGameOver(reader);
        }
        else if (type == NetworkPacketType::ArenaSnapshotAck && role == MultiplayerRole::Host)
        {
            processArenaSnapshotAck();
        }
        else if (type == NetworkPacketType::Handshake)
        {
            processHandshake();
        }
        else if (type == NetworkPacketType::ExplosionEvent && role == MultiplayerRole::Client)
        {
            processExplosionEvent(reader, bombManager);
        }
    }
}

void NetworkGameManager::processClientState(PacketReader& reader, RemotePlayer& remotePlayer, BombManager& bombManager)
{
    glm::vec3 headPosition;
    glm::vec3 velocity;
    glm::vec3 forward;
    float rotationY = 0.0f;
    float height = 1.8f;
    float radius = 0.32f;
    bool crouching = false;
    bool onGround = true;
    bool alive = true;
    bool actionPressed = false;

    if (!reader.readVec3(headPosition) || !reader.readVec3(velocity) || !reader.readVec3(forward) || !reader.readFloat(rotationY) || !reader.readFloat(height) || !reader.readFloat(radius) || !reader.readBool(crouching) || !reader.readBool(onGround) || !reader.readBool(alive) || !reader.readBool(actionPressed))
    {
        return;
    }

    if (matchStarted && !arenaSnapshotAckReceived)
    {
        processArenaSnapshotAck();
    }

    lastClientState.headPosition = headPosition;
    lastClientState.feetPosition = headPosition - glm::vec3(0.0f, height, 0.0f);
    lastClientState.velocity = velocity;
    lastClientState.forward = glm::length(forward) > 0.001f ? glm::normalize(forward) : glm::vec3(0.0f, 0.0f, -1.0f);
    lastClientState.height = height;
    lastClientState.radius = radius;
    lastClientState.alive = alive;

    remotePlayer.setState(headPosition, velocity, rotationY, height, radius, crouching, onGround, alive);
    bombManager.setHeldBombPosition(1, remotePlayer.getHeldBombPosition());

    if (actionPressed)
    {
        bombManager.handleMultiplayerAction(1, headPosition, height, lastClientState.forward, velocity);
    }
}

void NetworkGameManager::processWorldState(PacketReader& reader, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    glm::vec3 hostHead;
    glm::vec3 hostVelocity;
    float hostRotationY = 0.0f;
    float hostHeight = 1.8f;
    float hostRadius = 0.32f;
    bool hostCrouching = false;
    bool hostOnGround = true;
    bool hostAlive = true;

    glm::vec3 clientHead;
    glm::vec3 clientVelocity;
    float clientRotationY = 0.0f;
    float clientHeight = 1.8f;
    float clientRadius = 0.32f;
    bool clientCrouching = false;
    bool clientOnGround = true;
    bool clientAlive = true;
    int32_t bombCount = 0;

    if (!reader.readVec3(hostHead) || !reader.readVec3(hostVelocity) || !reader.readFloat(hostRotationY) || !reader.readFloat(hostHeight) || !reader.readFloat(hostRadius) || !reader.readBool(hostCrouching) || !reader.readBool(hostOnGround) || !reader.readBool(hostAlive))
    {
        return;
    }

    if (!reader.readVec3(clientHead) || !reader.readVec3(clientVelocity) || !reader.readFloat(clientRotationY) || !reader.readFloat(clientHeight) || !reader.readFloat(clientRadius) || !reader.readBool(clientCrouching) || !reader.readBool(clientOnGround) || !reader.readBool(clientAlive))
    {
        return;
    }

    if (!reader.readInt32(bombCount) || bombCount < 0 || bombCount > 64)
    {
        return;
    }

    std::vector<BombSnapshot> bombSnapshot;

    for (int32_t i = 0; i < bombCount; i++)
    {
        BombSnapshot bomb;

        if (!readBombSnapshot(reader, bomb))
        {
            return;
        }

        bombSnapshot.push_back(bomb);
    }

    remotePlayer.setState(hostHead, hostVelocity, hostRotationY, hostHeight, hostRadius, hostCrouching, hostOnGround, hostAlive);
    bombManager.applySnapshot(bombSnapshot);
}

void NetworkGameManager::processArenaSnapshotBegin(PacketReader& reader)
{
    if (matchStarted)
    {
        sendArenaSnapshotAck();
        return;
    }

    int32_t totalBlocks = 0;

    if (!reader.readInt32(totalBlocks) || totalBlocks < 0 || totalBlocks > 50000)
    {
        return;
    }

    expectedArenaBlocks = totalBlocks;
    incomingArenaSnapshot.clear();
    receivingArenaSnapshot = true;
    waitingForArenaSnapshot = true;
}

void NetworkGameManager::processArenaSnapshotChunk(PacketReader& reader)
{
    if (!receivingArenaSnapshot)
    {
        return;
    }

    int32_t count = 0;

    if (!reader.readInt32(count) || count < 0 || count > ARENA_BLOCKS_PER_PACKET)
    {
        return;
    }

    for (int32_t i = 0; i < count; i++)
    {
        BlockSnapshot blockSnapshot;

        if (!readBlockSnapshot(reader, blockSnapshot))
        {
            return;
        }

        incomingArenaSnapshot.push_back(blockSnapshot);
    }
}

void NetworkGameManager::processArenaSnapshotEnd(Arena& arena, CollisionSystem& collisionSystem, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    if (!receivingArenaSnapshot)
    {
        return;
    }

    if ((int)incomingArenaSnapshot.size() != expectedArenaBlocks)
    {
        return;
    }

    arena.loadFromSnapshot(incomingArenaSnapshot);
    collisionSystem.setArena(&arena);
    player.setPosition(arena.getPlayerTwoSpawn());
    player.resetView();
    bombManager.reset();

    remotePlayer.load("assets/textures/player/team.png");
    remotePlayer.reset(arena.getPlayerOneFeetSpawn());

    receivingArenaSnapshot = false;
    waitingForArenaSnapshot = false;
    matchStarted = true;
    matchStartedEvent = true;
    sendTimer = 0.0f;
    sendArenaSnapshotAck();

}

void NetworkGameManager::processBlockDestroyed(PacketReader& reader, Arena& arena)
{
    int32_t count = 0;

    if (!reader.readInt32(count) || count < 0 || count > DESTROYED_BLOCKS_PER_PACKET)
    {
        return;
    }

    std::vector<glm::ivec3> blocks;

    for (int32_t i = 0; i < count; i++)
    {
        glm::ivec3 position;

        if (!reader.readIVec3(position))
        {
            return;
        }

        blocks.push_back(position);
    }

    arena.destroyBlocksAt(blocks);
}

void NetworkGameManager::processGameOver(PacketReader& reader)
{
    std::string winner;

    if (!reader.readString(winner))
    {
        return;
    }

    gameOverWinner = winner;
    gameOverEvent = true;
    gameOverSent = true;
    leaveLobbyTimer = 1.0f;
    matchStarted = false;
}

void NetworkGameManager::processArenaSnapshotAck()
{
    if (!p2pHandshakeComplete)
    {
        p2pHandshakeComplete = true;
    }

    if (arenaSnapshotAckReceived)
    {
        return;
    }

    arenaSnapshotAckReceived = true;
    arenaSnapshotSendActive = false;
    arenaSnapshotBeginSent = false;
    arenaSnapshotEndSent = false;
    arenaSnapshotSendIndex = 0;
    arenaSnapshotResendTimer = 0.0f;
    outgoingArenaSnapshot.clear();

}

void NetworkGameManager::processHandshake()
{
    if (p2pHandshakeComplete)
    {
        return;
    }

    p2pHandshakeComplete = true;
    sendHandshake(true);
}

void NetworkGameManager::processExplosionEvent(PacketReader& reader, BombManager& bombManager)
{
    glm::vec3 position;
    float radius = 0.0f;

    if (!reader.readVec3(position) || !reader.readFloat(radius))
    {
        return;
    }

    bombManager.addExplosionVisual(position);
}

void NetworkGameManager::updateHost(float deltaTime, Arena& arena, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    if (remotePlayer.isAlive())
    {
        bombManager.setHeldBombPosition(1, remotePlayer.getHeldBombPosition());
    }

    bool hostHit = false;
    bool clientHit = false;

    bombManager.updateMultiplayerHost(deltaTime, arena, player, lastClientState, hostHit, clientHit);
    sendExplosionEvents(bombManager);

    std::vector<glm::ivec3> destroyedBlocks = arena.consumeDestroyedBlocks();

    if (!destroyedBlocks.empty())
    {
        sendDestroyedBlocks(destroyedBlocks);
    }

    if (hostHit)
    {
        sendGameOver("RED WON");
        return;
    }

    if (clientHit)
    {
        sendGameOver("GREEN WON");
        return;
    }

    sendTimer += deltaTime;

    if (sendTimer >= SEND_INTERVAL)
    {
        sendTimer = 0.0f;
        sendWorldState(player, bombManager, remotePlayer);
    }
}

void NetworkGameManager::updateClient(float deltaTime, Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    bombManager.updateClientVisuals(deltaTime);

    sendTimer += deltaTime;

    bool actionPressed = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);

    if (sendTimer >= SEND_INTERVAL || actionPressed)
    {
        sendTimer = 0.0f;
        sendClientState(player, actionPressed);
    }
}

void NetworkGameManager::beginArenaSnapshotSend(const std::vector<BlockSnapshot>& snapshot)
{
    sendHandshake(true);
    outgoingArenaSnapshot = snapshot;
    arenaSnapshotSendIndex = 0;
    arenaSnapshotBeginSent = false;
    arenaSnapshotEndSent = false;
    arenaSnapshotAckReceived = false;
    arenaSnapshotResendTimer = 0.0f;
    arenaSnapshotSendActive = true;
}

void NetworkGameManager::updateArenaSnapshotSend()
{
    if (transport == nullptr || !transport->hasRemoteUser() || !arenaSnapshotSendActive)
    {
        return;
    }

    if (!arenaSnapshotBeginSent)
    {
        PacketWriter begin(NetworkPacketType::ArenaSnapshotBegin);
        begin.writeInt32((int32_t)outgoingArenaSnapshot.size());

        if (!transport->sendPacket(begin.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered))
        {
            return;
        }

        arenaSnapshotBeginSent = true;
    }

    int chunksSent = 0;

    while (arenaSnapshotSendIndex < outgoingArenaSnapshot.size() && chunksSent < ARENA_SNAPSHOT_CHUNKS_PER_UPDATE)
    {
        PacketWriter chunk(NetworkPacketType::ArenaSnapshotChunk);
        int32_t count = (int32_t)std::min((size_t)ARENA_BLOCKS_PER_PACKET, outgoingArenaSnapshot.size() - arenaSnapshotSendIndex);
        chunk.writeInt32(count);

        for (int32_t i = 0; i < count; i++)
        {
            writeBlockSnapshot(chunk, outgoingArenaSnapshot[arenaSnapshotSendIndex + (size_t)i]);
        }

        if (!transport->sendPacket(chunk.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered))
        {
            return;
        }

        arenaSnapshotSendIndex += (size_t)count;
        chunksSent++;
    }

    if (arenaSnapshotSendIndex >= outgoingArenaSnapshot.size())
    {
        PacketWriter end(NetworkPacketType::ArenaSnapshotEnd);

        if (!transport->sendPacket(end.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered))
        {
            return;
        }

        arenaSnapshotSendActive = false;
        arenaSnapshotBeginSent = false;
        arenaSnapshotEndSent = true;
        arenaSnapshotSendIndex = 0;
        arenaSnapshotResendTimer = 0.0f;

    }
}

void NetworkGameManager::updateArenaSnapshotResend(float deltaTime)
{
    if (transport == nullptr || !transport->hasRemoteUser() || arenaSnapshotAckReceived || arenaSnapshotSendActive || outgoingArenaSnapshot.empty())
    {
        return;
    }

    if (!arenaSnapshotEndSent)
    {
        return;
    }

    arenaSnapshotResendTimer += deltaTime;

    if (arenaSnapshotResendTimer < 1.0f)
    {
        return;
    }

    arenaSnapshotSendIndex = 0;
    arenaSnapshotBeginSent = false;
    arenaSnapshotEndSent = false;
    arenaSnapshotResendTimer = 0.0f;
    arenaSnapshotSendActive = true;

}

void NetworkGameManager::sendArenaSnapshotAck()
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        return;
    }

    PacketWriter writer(NetworkPacketType::ArenaSnapshotAck);
    transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered);
}

void NetworkGameManager::updateHandshake(float deltaTime)
{
    handshakeTimer += deltaTime;

    if (p2pHandshakeComplete && handshakeTimer < 2.0f)
    {
        return;
    }

    if (!p2pHandshakeComplete && handshakeTimer < 0.35f)
    {
        return;
    }

    sendHandshake(false);
}

void NetworkGameManager::sendHandshake(bool force)
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        return;
    }

    if (!force && handshakeTimer < 0.35f)
    {
        return;
    }

    PacketWriter writer(NetworkPacketType::Handshake);
    transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered);
    handshakeTimer = 0.0f;
}

void NetworkGameManager::sendClientState(Player& player, bool actionPressed)
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        return;
    }

    glm::vec3 front = player.getCamera().getFront();

    PacketWriter writer(NetworkPacketType::ClientState);
    writer.writeVec3(player.getPosition());
    writer.writeVec3(player.getVelocity());
    writer.writeVec3(front);
    writer.writeFloat(getPlayerRotationY(player));
    writer.writeFloat(player.getCurrentHeight());
    writer.writeFloat(player.getCollisionRadius());
    writer.writeBool(player.getIsCrouching());
    writer.writeBool(player.getOnGround());
    writer.writeBool(true);
    writer.writeBool(actionPressed);

    EOS_EPacketReliability reliability = actionPressed ? EOS_EPacketReliability::EOS_PR_ReliableOrdered : EOS_EPacketReliability::EOS_PR_UnreliableUnordered;
    transport->sendPacket(writer.getData(), reliability);
}

void NetworkGameManager::sendWorldState(Player& player, BombManager& bombManager, RemotePlayer& remotePlayer)
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        return;
    }

    std::vector<BombSnapshot> bombs = bombManager.createSnapshot();

    PacketWriter writer(NetworkPacketType::WorldState);
    writer.writeVec3(player.getPosition());
    writer.writeVec3(player.getVelocity());
    writer.writeFloat(getPlayerRotationY(player));
    writer.writeFloat(player.getCurrentHeight());
    writer.writeFloat(player.getCollisionRadius());
    writer.writeBool(player.getIsCrouching());
    writer.writeBool(player.getOnGround());
    writer.writeBool(true);

    writer.writeVec3(lastClientState.headPosition);
    writer.writeVec3(lastClientState.velocity);
    writer.writeFloat(remotePlayer.getRotationY());
    writer.writeFloat(lastClientState.height);
    writer.writeFloat(lastClientState.radius);
    writer.writeBool(remotePlayer.getIsCrouching());
    writer.writeBool(remotePlayer.getOnGround());
    writer.writeBool(lastClientState.alive);

    writer.writeInt32((int32_t)bombs.size());

    for (const BombSnapshot& bomb : bombs)
    {
        writeBombSnapshot(writer, bomb);
    }

    transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_UnreliableUnordered);
}

void NetworkGameManager::sendDestroyedBlocks(const std::vector<glm::ivec3>& destroyedBlocks)
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        return;
    }

    for (size_t index = 0; index < destroyedBlocks.size(); index += DESTROYED_BLOCKS_PER_PACKET)
    {
        PacketWriter writer(NetworkPacketType::BlockDestroyed);
        int32_t count = (int32_t)std::min((size_t)DESTROYED_BLOCKS_PER_PACKET, destroyedBlocks.size() - index);
        writer.writeInt32(count);

        for (int32_t i = 0; i < count; i++)
        {
            writer.writeIVec3(destroyedBlocks[index + (size_t)i]);
        }

        transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered);
    }
}

void NetworkGameManager::sendGameOver(const std::string& winnerText)
{
    if (gameOverSent)
    {
        return;
    }

    gameOverSent = true;
    gameOverWinner = winnerText;
    gameOverEvent = true;
    matchStarted = false;
    leaveLobbyTimer = 1.0f;

    if (transport != nullptr && transport->hasRemoteUser())
    {
        PacketWriter writer(NetworkPacketType::GameOver);
        writer.writeString(winnerText);
        transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered);
    }
}

void NetworkGameManager::sendExplosionEvents(BombManager& bombManager)
{
    if (transport == nullptr || !transport->hasRemoteUser())
    {
        bombManager.consumeExplosionEvents();
        return;
    }

    std::vector<glm::vec3> events = bombManager.consumeExplosionEvents();

    for (const glm::vec3& position : events)
    {
        PacketWriter writer(NetworkPacketType::ExplosionEvent);
        writer.writeVec3(position);
        writer.writeFloat(bombManager.getExplosionRadius());
        transport->sendPacket(writer.getData(), EOS_EPacketReliability::EOS_PR_ReliableOrdered);
    }
}

void NetworkGameManager::writeBlockSnapshot(PacketWriter& writer, const BlockSnapshot& blockSnapshot)
{
    writer.writeIVec3(blockSnapshot.position);
    writer.writeInt32((int32_t)blockSnapshot.type);
    writer.writeVec4(blockSnapshot.color);
}

bool NetworkGameManager::readBlockSnapshot(PacketReader& reader, BlockSnapshot& blockSnapshot)
{
    int32_t type = 0;

    if (!reader.readIVec3(blockSnapshot.position) || !reader.readInt32(type) || !reader.readVec4(blockSnapshot.color))
    {
        return false;
    }

    blockSnapshot.type = (BlockType)type;
    return true;
}

void NetworkGameManager::writeBombSnapshot(PacketWriter& writer, const BombSnapshot& bombSnapshot)
{
    writer.writeInt32(bombSnapshot.state);
    writer.writeVec3(bombSnapshot.position);
    writer.writeVec3(bombSnapshot.velocity);
    writer.writeFloat(bombSnapshot.radius);
    writer.writeFloat(bombSnapshot.pickupLifeRemaining);
    writer.writeFloat(bombSnapshot.fuseRemaining);
    writer.writeFloat(bombSnapshot.fuseDuration);
    writer.writeBool(bombSnapshot.fuseStarted);
    writer.writeInt32(bombSnapshot.holderId);
    writer.writeInt32(bombSnapshot.lastHolderId);
    writer.writeFloat(bombSnapshot.holderIgnoreTimer);
}

bool NetworkGameManager::readBombSnapshot(PacketReader& reader, BombSnapshot& bombSnapshot)
{
    return reader.readInt32(bombSnapshot.state) && reader.readVec3(bombSnapshot.position) && reader.readVec3(bombSnapshot.velocity) && reader.readFloat(bombSnapshot.radius) && reader.readFloat(bombSnapshot.pickupLifeRemaining) && reader.readFloat(bombSnapshot.fuseRemaining) && reader.readFloat(bombSnapshot.fuseDuration) && reader.readBool(bombSnapshot.fuseStarted) && reader.readInt32(bombSnapshot.holderId) && reader.readInt32(bombSnapshot.lastHolderId) && reader.readFloat(bombSnapshot.holderIgnoreTimer);
}

float NetworkGameManager::getPlayerRotationY(Player& player) const
{
    glm::vec3 front = player.getCamera().getFront();
    front.y = 0.0f;

    if (glm::length(front) <= 0.001f)
    {
        return 0.0f;
    }

    front = glm::normalize(front);
    return glm::degrees(std::atan2(front.x, front.z));
}

MultiplayerCharacterState NetworkGameManager::createHostState(Player& player) const
{
    MultiplayerCharacterState state;
    state.headPosition = player.getPosition();
    state.feetPosition = player.getPosition() - glm::vec3(0.0f, player.getCurrentHeight(), 0.0f);
    state.velocity = player.getVelocity();
    state.forward = player.getCamera().getFront();
    state.height = player.getCurrentHeight();
    state.radius = player.getCollisionRadius();
    state.alive = true;
    return state;
}
