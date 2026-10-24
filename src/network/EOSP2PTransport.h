#ifndef BOMBGAME_EOSP2PTRANSPORT_H
#define BOMBGAME_EOSP2PTRANSPORT_H

#include "EOSManager.h"

#include <eos_p2p.h>
#include <eos_common.h>

#include <cstdint>
#include <string>
#include <vector>

class EOSP2PTransport {
public:
    EOSP2PTransport();
    ~EOSP2PTransport();

    void initialize(EOSManager* eosManager);
    void shutdown();
    void update();

    void setRemoteUser(EOS_ProductUserId remoteUserId);
    void clearRemoteUser();

    void sendPing();
    void sendPong();
    bool sendText(const std::string& text);
    bool sendPacket(const std::vector<uint8_t>& data, EOS_EPacketReliability reliability);
    bool pollPacket(std::vector<uint8_t>& data);

    bool isReady() const;
    bool hasRemoteUser() const;
    const std::string& getLastMessage() const;

private:
    EOSManager* eosManager;
    EOS_HP2P p2pHandle;
    EOS_ProductUserId remoteUserId;
    EOS_P2P_SocketId socketId;
    EOS_NotificationId connectionRequestNotificationId;

    std::string remoteUserText;
    std::string acceptedRemoteUserText;
    std::string lastMessage;
    std::vector<std::vector<uint8_t>> receivedPackets;
    bool initialized;

    void registerConnectionRequestNotification();
    void unregisterConnectionRequestNotification();
    void acceptConnection(EOS_ProductUserId remoteUserId);
    void receivePackets();
    std::string productUserIdToString(EOS_ProductUserId userId) const;

    static void EOS_CALL handleConnectionRequest(const EOS_P2P_OnIncomingConnectionRequestInfo* data);
};

#endif
