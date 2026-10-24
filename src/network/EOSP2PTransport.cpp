#include "EOSP2PTransport.h"

#include <iostream>
#include <cstring>

EOSP2PTransport::EOSP2PTransport()
{
    eosManager = nullptr;
    p2pHandle = nullptr;
    remoteUserId = nullptr;
    connectionRequestNotificationId = EOS_INVALID_NOTIFICATIONID;
    remoteUserText = "";
    acceptedRemoteUserText = "";
    lastMessage = "";
    initialized = false;

    socketId = {};
    socketId.ApiVersion = EOS_P2P_SOCKETID_API_LATEST;
    std::strncpy(socketId.SocketName, "BombGame", EOS_P2P_SOCKETID_SOCKETNAME_SIZE - 1);
}

EOSP2PTransport::~EOSP2PTransport()
{
    shutdown();
}

void EOSP2PTransport::initialize(EOSManager* eosManager)
{
    this->eosManager = eosManager;

    if (this->eosManager == nullptr || this->eosManager->getPlatformHandle() == nullptr)
    {
        return;
    }

    p2pHandle = EOS_Platform_GetP2PInterface(this->eosManager->getPlatformHandle());

    if (p2pHandle == nullptr)
    {
        std::cout << "EOS_Platform_GetP2PInterface failed" << std::endl;
        return;
    }

    initialized = true;
    registerConnectionRequestNotification();
}

void EOSP2PTransport::shutdown()
{
    unregisterConnectionRequestNotification();
    eosManager = nullptr;
    p2pHandle = nullptr;
    remoteUserId = nullptr;
    remoteUserText = "";
    acceptedRemoteUserText = "";
    lastMessage = "";
    receivedPackets.clear();
    initialized = false;
}

void EOSP2PTransport::update()
{
    if (!isReady())
    {
        return;
    }

    registerConnectionRequestNotification();

    if (remoteUserId != nullptr)
    {
        acceptConnection(remoteUserId);
    }

    receivePackets();
}

void EOSP2PTransport::setRemoteUser(EOS_ProductUserId remoteUserId)
{
    if (remoteUserId == nullptr)
    {
        return;
    }

    std::string newRemoteUserText = productUserIdToString(remoteUserId);

    if (newRemoteUserText.empty())
    {
        return;
    }

    this->remoteUserId = remoteUserId;
    remoteUserText = newRemoteUserText;
    acceptConnection(remoteUserId);
}

void EOSP2PTransport::clearRemoteUser()
{
    remoteUserId = nullptr;
    remoteUserText = "";
    acceptedRemoteUserText = "";
    receivedPackets.clear();
}

void EOSP2PTransport::sendPing()
{
    sendText("PING");
}

void EOSP2PTransport::sendPong()
{
    sendText("PONG");
}

bool EOSP2PTransport::sendText(const std::string& text)
{
    std::vector<uint8_t> data;

    for (char character : text)
    {
        data.push_back((uint8_t)character);
    }

    bool result = sendPacket(data, EOS_EPacketReliability::EOS_PR_ReliableOrdered);

    return result;
}

bool EOSP2PTransport::sendPacket(const std::vector<uint8_t>& data, EOS_EPacketReliability reliability)
{
    if (!isReady() || remoteUserId == nullptr || data.empty())
    {
        return false;
    }

    acceptConnection(remoteUserId);

    EOS_P2P_SendPacketOptions options = {};
    options.ApiVersion = EOS_P2P_SENDPACKET_API_LATEST;
    options.LocalUserId = eosManager->getLocalUserId();
    options.RemoteUserId = remoteUserId;
    options.SocketId = &socketId;
    options.Channel = 0;
    options.DataLengthBytes = (uint32_t)data.size();
    options.Data = data.data();
    options.bAllowDelayedDelivery = EOS_TRUE;
    options.Reliability = reliability;
    options.bDisableAutoAcceptConnection = EOS_FALSE;

    EOS_EResult result = EOS_P2P_SendPacket(p2pHandle, &options);

    if (result != EOS_EResult::EOS_Success)
    {
        std::cout << "EOS_P2P_SendPacket failed: " << static_cast<int>(result) << std::endl;
        return false;
    }

    return true;
}

bool EOSP2PTransport::pollPacket(std::vector<uint8_t>& data)
{
    if (receivedPackets.empty())
    {
        return false;
    }

    data = receivedPackets.front();
    receivedPackets.erase(receivedPackets.begin());
    return true;
}

bool EOSP2PTransport::isReady() const
{
    return initialized && eosManager != nullptr && eosManager->isLoggedIn() && p2pHandle != nullptr;
}

bool EOSP2PTransport::hasRemoteUser() const
{
    return remoteUserId != nullptr;
}

const std::string& EOSP2PTransport::getLastMessage() const
{
    return lastMessage;
}

void EOSP2PTransport::registerConnectionRequestNotification()
{
    if (!isReady() || connectionRequestNotificationId != EOS_INVALID_NOTIFICATIONID)
    {
        return;
    }

    EOS_P2P_AddNotifyPeerConnectionRequestOptions options = {};
    options.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST;
    options.LocalUserId = eosManager->getLocalUserId();
    options.SocketId = &socketId;

    connectionRequestNotificationId = EOS_P2P_AddNotifyPeerConnectionRequest(p2pHandle, &options, this, &EOSP2PTransport::handleConnectionRequest);
}

void EOSP2PTransport::unregisterConnectionRequestNotification()
{
    if (p2pHandle == nullptr || connectionRequestNotificationId == EOS_INVALID_NOTIFICATIONID)
    {
        return;
    }

    EOS_P2P_RemoveNotifyPeerConnectionRequest(p2pHandle, connectionRequestNotificationId);
    connectionRequestNotificationId = EOS_INVALID_NOTIFICATIONID;
}

void EOSP2PTransport::acceptConnection(EOS_ProductUserId remoteUserId)
{
    if (!isReady() || remoteUserId == nullptr)
    {
        return;
    }

    std::string userText = productUserIdToString(remoteUserId);

    if (userText.empty())
    {
        return;
    }

    if (acceptedRemoteUserText == userText)
    {
        return;
    }

    EOS_P2P_AcceptConnectionOptions options = {};
    options.ApiVersion = EOS_P2P_ACCEPTCONNECTION_API_LATEST;
    options.LocalUserId = eosManager->getLocalUserId();
    options.RemoteUserId = remoteUserId;
    options.SocketId = &socketId;

    EOS_EResult result = EOS_P2P_AcceptConnection(p2pHandle, &options);

    if (result != EOS_EResult::EOS_Success)
    {
        std::cout << "EOS_P2P_AcceptConnection failed: " << static_cast<int>(result) << std::endl;
        return;
    }

    acceptedRemoteUserText = userText;
}

void EOSP2PTransport::receivePackets()
{
    if (!isReady())
    {
        return;
    }

    while (true)
    {
        uint32_t packetSize = 0;

        EOS_P2P_GetNextReceivedPacketSizeOptions sizeOptions = {};
        sizeOptions.ApiVersion = EOS_P2P_GETNEXTRECEIVEDPACKETSIZE_API_LATEST;
        sizeOptions.LocalUserId = eosManager->getLocalUserId();
        sizeOptions.RequestedChannel = nullptr;

        EOS_EResult sizeResult = EOS_P2P_GetNextReceivedPacketSize(p2pHandle, &sizeOptions, &packetSize);

        if (sizeResult == EOS_EResult::EOS_NotFound)
        {
            return;
        }

        if (sizeResult != EOS_EResult::EOS_Success || packetSize == 0)
        {
            std::cout << "EOS_P2P_GetNextReceivedPacketSize failed: " << static_cast<int>(sizeResult) << std::endl;
            return;
        }

        std::vector<uint8_t> data(packetSize, 0);
        EOS_ProductUserId peerId = nullptr;
        EOS_P2P_SocketId incomingSocketId = {};
        uint8_t channel = 0;
        uint32_t bytesWritten = 0;

        EOS_P2P_ReceivePacketOptions receiveOptions = {};
        receiveOptions.ApiVersion = EOS_P2P_RECEIVEPACKET_API_LATEST;
        receiveOptions.LocalUserId = eosManager->getLocalUserId();
        receiveOptions.MaxDataSizeBytes = packetSize;
        receiveOptions.RequestedChannel = nullptr;

        EOS_EResult receiveResult = EOS_P2P_ReceivePacket(p2pHandle, &receiveOptions, &peerId, &incomingSocketId, &channel, data.data(), &bytesWritten);

        if (receiveResult != EOS_EResult::EOS_Success)
        {
            std::cout << "EOS_P2P_ReceivePacket failed: " << static_cast<int>(receiveResult) << std::endl;
            return;
        }

        data.resize(bytesWritten);
        setRemoteUser(peerId);

        std::string text(data.begin(), data.end());

        if (text == "PING")
        {
            lastMessage = text;
            sendPong();
            continue;
        }

        if (text == "PONG")
        {
            lastMessage = text;
            continue;
        }

        receivedPackets.push_back(data);
    }
}

std::string EOSP2PTransport::productUserIdToString(EOS_ProductUserId userId) const
{
    if (userId == nullptr)
    {
        return "";
    }

    char buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
    int32_t bufferLength = sizeof(buffer);
    EOS_EResult result = EOS_ProductUserId_ToString(userId, buffer, &bufferLength);

    if (result != EOS_EResult::EOS_Success)
    {
        return "";
    }

    return std::string(buffer);
}

void EOSP2PTransport::handleConnectionRequest(const EOS_P2P_OnIncomingConnectionRequestInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSP2PTransport* transport = static_cast<EOSP2PTransport*>(data->ClientData);
    transport->acceptedRemoteUserText = "";
    transport->setRemoteUser(data->RemoteUserId);
}
