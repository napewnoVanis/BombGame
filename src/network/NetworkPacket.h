#ifndef BOMBGAME_NETWORKPACKET_H
#define BOMBGAME_NETWORKPACKET_H

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

#include <eos_p2p.h>

enum class NetworkPacketType : uint8_t {
    ClientState = 1,
    WorldState = 2,
    ArenaSnapshotBegin = 3,
    ArenaSnapshotChunk = 4,
    ArenaSnapshotEnd = 5,
    BlockDestroyed = 6,
    GameOver = 7,
    ArenaSnapshotAck = 8,
    Handshake = 9,
    ExplosionEvent = 10
};

class PacketWriter {
public:
    PacketWriter();
    explicit PacketWriter(NetworkPacketType type);

    void writeUInt8(uint8_t value);
    void writeBool(bool value);
    void writeInt32(int32_t value);
    void writeFloat(float value);
    void writeString(const std::string& value);
    void writeVec3(glm::vec3 value);
    void writeIVec3(glm::ivec3 value);
    void writeVec4(glm::vec4 value);

    const std::vector<uint8_t>& getData() const;

private:
    std::vector<uint8_t> data;
};

class PacketReader {
public:
    explicit PacketReader(const std::vector<uint8_t>& data);

    bool readUInt8(uint8_t& value);
    bool readBool(bool& value);
    bool readInt32(int32_t& value);
    bool readFloat(float& value);
    bool readString(std::string& value);
    bool readVec3(glm::vec3& value);
    bool readIVec3(glm::ivec3& value);
    bool readVec4(glm::vec4& value);

    bool readPacketType(NetworkPacketType& type);
    bool isValid() const;

private:
    const std::vector<uint8_t>& data;
    size_t offset;
    bool valid;

    bool canRead(size_t count) const;
};

#endif
