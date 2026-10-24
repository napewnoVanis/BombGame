#include "EOSLobbyManager.h"

#include <iostream>
#include <cstdlib>
#include <ctime>

EOSLobbyManager::EOSLobbyManager()
{
    eosManager = nullptr;
    lobbyHandle = nullptr;
    memberStatusNotificationId = EOS_INVALID_NOTIFICATIONID;
    lobbyId = "";
    requestedLobbyId = "";
    statusText = "NOT CONNECTED";
    lastRemoteUserText = "";
    remoteUserId = nullptr;
    initialized = false;
    inLobby = false;
    busy = false;
    host = false;
}

EOSLobbyManager::~EOSLobbyManager()
{
    shutdown();
}

void EOSLobbyManager::initialize(EOSManager* eosManager)
{
    this->eosManager = eosManager;

    if (this->eosManager == nullptr || this->eosManager->getPlatformHandle() == nullptr)
    {
        statusText = "EOS NOT READY";
        return;
    }

    lobbyHandle = EOS_Platform_GetLobbyInterface(this->eosManager->getPlatformHandle());

    if (lobbyHandle == nullptr)
    {
        statusText = "LOBBY NOT READY";
        return;
    }

    initialized = true;
    statusText = "LOBBY READY";
    registerNotifications();
}

void EOSLobbyManager::shutdown()
{
    unregisterNotifications();
    lobbyHandle = nullptr;
    eosManager = nullptr;
    lobbyId = "";
    requestedLobbyId = "";
    statusText = "NOT CONNECTED";
    lastRemoteUserText = "";
    remoteUserId = nullptr;
    initialized = false;
    inLobby = false;
    busy = false;
    host = false;
}

void EOSLobbyManager::createLobby()
{
    if (!initialized || eosManager == nullptr || !eosManager->isLoggedIn() || busy)
    {
        statusText = "EOS LOGIN REQUIRED";
        return;
    }

    busy = true;
    statusText = "CREATING ROOM";
    requestedLobbyId = generateRoomCode();

    EOS_Lobby_CreateLobbyOptions options = {};
    options.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
    options.LocalUserId = eosManager->getLocalUserId();
    options.MaxLobbyMembers = 2;
    options.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
    options.bPresenceEnabled = EOS_FALSE;
    options.bAllowInvites = EOS_FALSE;
    options.BucketId = "BombGame";
    options.bDisableHostMigration = EOS_TRUE;
    options.bEnableRTCRoom = EOS_FALSE;
    options.LocalRTCOptions = nullptr;
    options.LobbyId = requestedLobbyId.c_str();
    options.bEnableJoinById = EOS_TRUE;
    options.bRejoinAfterKickRequiresInvite = EOS_FALSE;
    options.AllowedPlatformIds = nullptr;
    options.AllowedPlatformIdsCount = 0;
    options.bCrossplayOptOut = EOS_FALSE;
    options.RTCRoomJoinActionType = EOS_ELobbyRTCRoomJoinActionType::EOS_LRRJAT_ManualJoin;

    EOS_Lobby_CreateLobby(lobbyHandle, &options, this, &EOSLobbyManager::handleCreateLobbyComplete);
}

void EOSLobbyManager::joinLobbyById(const std::string& lobbyId)
{
    if (!initialized || eosManager == nullptr || !eosManager->isLoggedIn() || busy)
    {
        statusText = "EOS LOGIN REQUIRED";
        return;
    }

    std::string normalizedLobbyId = normalizeRoomCode(lobbyId);

    if (normalizedLobbyId.size() != 9)
    {
        statusText = "ENTER 9 DIGITS";
        return;
    }

    busy = true;
    statusText = "JOINING ROOM";
    requestedLobbyId = normalizedLobbyId;

    EOS_Lobby_JoinLobbyByIdOptions options = {};
    options.ApiVersion = EOS_LOBBY_JOINLOBBYBYID_API_LATEST;
    options.LobbyId = requestedLobbyId.c_str();
    options.LocalUserId = eosManager->getLocalUserId();
    options.bPresenceEnabled = EOS_FALSE;
    options.LocalRTCOptions = nullptr;
    options.bCrossplayOptOut = EOS_FALSE;
    options.RTCRoomJoinActionType = EOS_ELobbyRTCRoomJoinActionType::EOS_LRRJAT_ManualJoin;

    EOS_Lobby_JoinLobbyById(lobbyHandle, &options, this, &EOSLobbyManager::handleJoinLobbyByIdComplete);
}

void EOSLobbyManager::leaveLobby()
{
    if (!initialized || eosManager == nullptr || !eosManager->isLoggedIn() || !inLobby || lobbyId.empty())
    {
        return;
    }

    busy = true;
    statusText = "LEAVING ROOM";

    EOS_Lobby_LeaveLobbyOptions options = {};
    options.ApiVersion = EOS_LOBBY_LEAVELOBBY_API_LATEST;
    options.LocalUserId = eosManager->getLocalUserId();
    options.LobbyId = lobbyId.c_str();

    EOS_Lobby_LeaveLobby(lobbyHandle, &options, this, &EOSLobbyManager::handleLeaveLobbyComplete);
}

void EOSLobbyManager::refreshMembers()
{
    if (!inLobby)
    {
        return;
    }

    updateRemoteUserFromLobbyDetails();
}

bool EOSLobbyManager::isInitialized() const
{
    return initialized;
}

bool EOSLobbyManager::isInLobby() const
{
    return inLobby;
}

bool EOSLobbyManager::isBusy() const
{
    return busy;
}

bool EOSLobbyManager::isHost() const
{
    return host;
}

bool EOSLobbyManager::hasRemoteUser() const
{
    return remoteUserId != nullptr;
}

const std::string& EOSLobbyManager::getLobbyId() const
{
    return lobbyId;
}

const std::string& EOSLobbyManager::getStatusText() const
{
    return statusText;
}

EOS_ProductUserId EOSLobbyManager::getRemoteUserId() const
{
    return remoteUserId;
}

void EOSLobbyManager::registerNotifications()
{
    if (lobbyHandle == nullptr || memberStatusNotificationId != EOS_INVALID_NOTIFICATIONID)
    {
        return;
    }

    EOS_Lobby_AddNotifyLobbyMemberStatusReceivedOptions options = {};
    options.ApiVersion = EOS_LOBBY_ADDNOTIFYLOBBYMEMBERSTATUSRECEIVED_API_LATEST;

    memberStatusNotificationId = EOS_Lobby_AddNotifyLobbyMemberStatusReceived(lobbyHandle, &options, this, &EOSLobbyManager::handleLobbyMemberStatusReceived);
}

void EOSLobbyManager::unregisterNotifications()
{
    if (lobbyHandle == nullptr || memberStatusNotificationId == EOS_INVALID_NOTIFICATIONID)
    {
        return;
    }

    EOS_Lobby_RemoveNotifyLobbyMemberStatusReceived(lobbyHandle, memberStatusNotificationId);
    memberStatusNotificationId = EOS_INVALID_NOTIFICATIONID;
}

void EOSLobbyManager::updateRemoteUserFromLobbyDetails()
{
    if (lobbyHandle == nullptr || eosManager == nullptr || !eosManager->isLoggedIn() || lobbyId.empty())
    {
        return;
    }

    EOS_Lobby_CopyLobbyDetailsHandleOptions copyOptions = {};
    copyOptions.ApiVersion = EOS_LOBBY_COPYLOBBYDETAILSHANDLE_API_LATEST;
    copyOptions.LobbyId = lobbyId.c_str();
    copyOptions.LocalUserId = eosManager->getLocalUserId();

    EOS_HLobbyDetails lobbyDetails = nullptr;
    EOS_EResult copyResult = EOS_Lobby_CopyLobbyDetailsHandle(lobbyHandle, &copyOptions, &lobbyDetails);

    if (copyResult != EOS_EResult::EOS_Success || lobbyDetails == nullptr)
    {
        std::cout << "EOS_Lobby_CopyLobbyDetailsHandle failed: " << static_cast<int>(copyResult) << std::endl;
        return;
    }

    EOS_LobbyDetails_GetMemberCountOptions countOptions = {};
    countOptions.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERCOUNT_API_LATEST;

    uint32_t memberCount = EOS_LobbyDetails_GetMemberCount(lobbyDetails, &countOptions);
    remoteUserId = nullptr;

    std::string localUserText = productUserIdToString(eosManager->getLocalUserId());
    std::string remoteUserText = "";

    for (uint32_t i = 0; i < memberCount; i++)
    {
        EOS_LobbyDetails_GetMemberByIndexOptions memberOptions = {};
        memberOptions.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERBYINDEX_API_LATEST;
        memberOptions.MemberIndex = i;

        EOS_ProductUserId memberId = EOS_LobbyDetails_GetMemberByIndex(lobbyDetails, &memberOptions);

        if (memberId == nullptr)
        {
            continue;
        }

        std::string memberText = productUserIdToString(memberId);

        if (memberText != localUserText)
        {
            remoteUserId = memberId;
            remoteUserText = memberText;
            break;
        }
    }

    EOS_LobbyDetails_Release(lobbyDetails);

    if (remoteUserText != lastRemoteUserText)
    {
        lastRemoteUserText = remoteUserText;
    }

    if (remoteUserId != nullptr)
    {
        statusText = "PLAYER CONNECTED";
    }
    else if (inLobby && host)
    {
        statusText = "WAITING FOR PLAYER";
    }
}

std::string EOSLobbyManager::generateRoomCode() const
{
    int value = 100000000 + rand() % 900000000;
    return std::to_string(value);
}

std::string EOSLobbyManager::normalizeRoomCode(const std::string& text) const
{
    std::string result;

    for (char character : text)
    {
        if (character >= '0' && character <= '9')
        {
            result.push_back(character);
        }
    }

    if (result.size() > 9)
    {
        result.resize(9);
    }

    return result;
}

std::string EOSLobbyManager::productUserIdToString(EOS_ProductUserId userId) const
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

void EOSLobbyManager::handleCreateLobbyComplete(const EOS_Lobby_CreateLobbyCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSLobbyManager* manager = static_cast<EOSLobbyManager*>(data->ClientData);
    manager->busy = false;

    if (data->ResultCode != EOS_EResult::EOS_Success)
    {
        manager->statusText = "CREATE ROOM FAILED";
        std::cout << "EOS_Lobby_CreateLobby failed: " << static_cast<int>(data->ResultCode) << std::endl;
        return;
    }

    manager->lobbyId = data->LobbyId != nullptr ? data->LobbyId : manager->requestedLobbyId;
    manager->inLobby = true;
    manager->host = true;
    manager->remoteUserId = nullptr;
    manager->statusText = "WAITING FOR PLAYER";

    manager->updateRemoteUserFromLobbyDetails();
}

void EOSLobbyManager::handleJoinLobbyByIdComplete(const EOS_Lobby_JoinLobbyByIdCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSLobbyManager* manager = static_cast<EOSLobbyManager*>(data->ClientData);
    manager->busy = false;

    if (data->ResultCode != EOS_EResult::EOS_Success)
    {
        manager->statusText = "JOIN ROOM FAILED";
        std::cout << "EOS_Lobby_JoinLobbyById failed: " << static_cast<int>(data->ResultCode) << std::endl;
        return;
    }

    manager->lobbyId = data->LobbyId != nullptr ? data->LobbyId : manager->requestedLobbyId;
    manager->inLobby = true;
    manager->host = false;
    manager->statusText = "JOINED ROOM";

    manager->updateRemoteUserFromLobbyDetails();
}

void EOSLobbyManager::handleLeaveLobbyComplete(const EOS_Lobby_LeaveLobbyCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSLobbyManager* manager = static_cast<EOSLobbyManager*>(data->ClientData);
    manager->busy = false;
    manager->inLobby = false;
    manager->host = false;
    manager->remoteUserId = nullptr;
    manager->lobbyId = "";
    manager->requestedLobbyId = "";

    if (data->ResultCode != EOS_EResult::EOS_Success)
    {
        manager->statusText = "LEAVE ROOM FAILED";
        std::cout << "EOS_Lobby_LeaveLobby failed: " << static_cast<int>(data->ResultCode) << std::endl;
        return;
    }

    manager->statusText = "LEFT ROOM";
}

void EOSLobbyManager::handleLobbyMemberStatusReceived(const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSLobbyManager* manager = static_cast<EOSLobbyManager*>(data->ClientData);

    if (!manager->inLobby || manager->lobbyId.empty())
    {
        return;
    }

    manager->updateRemoteUserFromLobbyDetails();
}
