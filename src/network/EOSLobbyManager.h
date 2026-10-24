#ifndef BOMBGAME_EOSLOBBYMANAGER_H
#define BOMBGAME_EOSLOBBYMANAGER_H

#include "EOSManager.h"

#include <eos_lobby.h>
#include <eos_common.h>

#include <string>

class EOSLobbyManager {
public:
    EOSLobbyManager();
    ~EOSLobbyManager();

    void initialize(EOSManager* eosManager);
    void shutdown();

    void createLobby();
    void joinLobbyById(const std::string& lobbyId);
    void leaveLobby();
    void refreshMembers();

    bool isInitialized() const;
    bool isInLobby() const;
    bool isBusy() const;
    bool isHost() const;
    bool hasRemoteUser() const;

    const std::string& getLobbyId() const;
    const std::string& getStatusText() const;
    EOS_ProductUserId getRemoteUserId() const;

private:
    EOSManager* eosManager;
    EOS_HLobby lobbyHandle;
    EOS_NotificationId memberStatusNotificationId;

    std::string lobbyId;
    std::string requestedLobbyId;
    std::string statusText;
    std::string lastRemoteUserText;
    EOS_ProductUserId remoteUserId;

    bool initialized;
    bool inLobby;
    bool busy;
    bool host;

    void registerNotifications();
    void unregisterNotifications();
    void updateRemoteUserFromLobbyDetails();
    std::string generateRoomCode() const;
    std::string normalizeRoomCode(const std::string& text) const;
    std::string productUserIdToString(EOS_ProductUserId userId) const;

    static void EOS_CALL handleCreateLobbyComplete(const EOS_Lobby_CreateLobbyCallbackInfo* data);
    static void EOS_CALL handleJoinLobbyByIdComplete(const EOS_Lobby_JoinLobbyByIdCallbackInfo* data);
    static void EOS_CALL handleLeaveLobbyComplete(const EOS_Lobby_LeaveLobbyCallbackInfo* data);
    static void EOS_CALL handleLobbyMemberStatusReceived(const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo* data);
};

#endif
