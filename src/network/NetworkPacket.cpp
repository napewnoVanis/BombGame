#include "NetworkPacket.h"

#include <cstring>

PacketWriter::PacketWriter()
{
}

PacketWriter::PacketWriter(NetworkPacketType type)
{
    writeUInt8((uint8_t)type);
}

void PacketWriter::writeUInt8(uint8_t value)
{
    data.push_back(value);
}

void PacketWriter::writeBool(bool value)
{
    writeUInt8(value ? 1 : 0);
}

void PacketWriter::writeInt32(int32_t value)
{
    for (int i = 0; i < 4; i++)
    {
        data.push_back((uint8_t)((uint32_t)value >> (i * 8)));
    }
}

void PacketWriter::writeFloat(float value)
{
    uint32_t raw = 0;
    std::memcpy(&raw, &value, sizeof(float));

    for (int i = 0; i < 4; i++)
    {
        data.push_back((uint8_t)(raw >> (i * 8)));
    }
}

void PacketWriter::writeString(const std::string& value)
{
    writeInt32((int32_t)value.size());

    for (char character : value)
    {
        data.push_back((uint8_t)character);
    }
}

void PacketWriter::writeVec3(glm::vec3 value)
{
    writeFloat(value.x);
    writeFloat(value.y);
    writeFloat(value.z);
}

void PacketWriter::writeIVec3(glm::ivec3 value)
{
    writeInt32(value.x);
    writeInt32(value.y);
    writeInt32(value.z);
}

void PacketWriter::writeVec4(glm::vec4 value)
{
    writeFloat(value.x);
    writeFloat(value.y);
    writeFloat(value.z);
    writeFloat(value.w);
}

const std::vector<uint8_t>& PacketWriter::getData() const
{
    return data;
}

PacketReader::PacketReader(const std::vector<uint8_t>& data) : data(data)
{
    offset = 0;
    valid = true;
}

bool PacketReader::readUInt8(uint8_t& value)
{
    if (!canRead(1))
    {
        valid = false;
        return false;
    }

    value = data[offset];
    offset++;
    return true;
}

bool PacketReader::readBool(bool& value)
{
    uint8_t raw = 0;

    if (!readUInt8(raw))
    {
        return false;
    }

    value = raw != 0;
    return true;
}

bool PacketReader::readInt32(int32_t& value)
{
    if (!canRead(4))
    {
        valid = false;
        return false;
    }

    uint32_t raw = 0;

    for (int i = 0; i < 4; i++)
    {
        raw |= (uint32_t)data[offset + i] << (i * 8);
    }

    offset += 4;
    value = (int32_t)raw;
    return true;
}

bool PacketReader::readFloat(float& value)
{
    if (!canRead(4))
    {
        valid = false;
        return false;
    }

    uint32_t raw = 0;

    for (int i = 0; i < 4; i++)
    {
        raw |= (uint32_t)data[offset + i] << (i * 8);
    }

    offset += 4;
    std::memcpy(&value, &raw, sizeof(float));
    return true;
}

bool PacketReader::readString(std::string& value)
{
    int32_t length = 0;

    if (!readInt32(length))
    {
        return false;
    }

    if (length < 0 || length > 4096 || !canRead((size_t)length))
    {
        valid = false;
        return false;
    }

    value.clear();

    for (int32_t i = 0; i < length; i++)
    {
        value.push_back((char)data[offset + i]);
    }

    offset += (size_t)length;
    return true;
}

bool PacketReader::readVec3(glm::vec3& value)
{
    return readFloat(value.x) && readFloat(value.y) && readFloat(value.z);
}

bool PacketReader::readIVec3(glm::ivec3& value)
{
    return readInt32(value.x) && readInt32(value.y) && readInt32(value.z);
}

bool PacketReader::readVec4(glm::vec4& value)
{
    return readFloat(value.x) && readFloat(value.y) && readFloat(value.z) && readFloat(value.w);
}

bool PacketReader::readPacketType(NetworkPacketType& type)
{
    uint8_t raw = 0;

    if (!readUInt8(raw))
    {
        return false;
    }

    type = (NetworkPacketType)raw;
    return true;
}

bool PacketReader::isValid() const
{
    return valid;
}

bool PacketReader::canRead(size_t count) const
{
    return valid && offset + count <= data.size();
}
