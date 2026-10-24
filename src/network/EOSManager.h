#ifndef BOMBGAME_EOSMANAGER_H
#define BOMBGAME_EOSMANAGER_H

#include <eos_sdk.h>
#include <eos_connect.h>

class EOSManager {
public:
    EOSManager();
    ~EOSManager();

    bool initialize();
    void tick();
    void shutdown();

    void loginWithDeviceId();

    bool isInitialized() const;
    bool isLoggedIn() const;

    EOS_HPlatform getPlatformHandle() const;
    EOS_ProductUserId getLocalUserId() const;

private:
    EOS_HPlatform platformHandle;
    EOS_ProductUserId localUserId;

    bool sdkInitialized;
    bool loginStarted;
    bool loggedIn;

    void startConnectLogin();
    void createConnectUser(EOS_ContinuanceToken continuanceToken);

    static void EOS_CALL handleCreateDeviceIdComplete(const EOS_Connect_CreateDeviceIdCallbackInfo* data);
    static void EOS_CALL handleConnectLoginComplete(const EOS_Connect_LoginCallbackInfo* data);
    static void EOS_CALL handleCreateUserComplete(const EOS_Connect_CreateUserCallbackInfo* data);
};

#endif
