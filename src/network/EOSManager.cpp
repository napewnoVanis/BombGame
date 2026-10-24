#include "EOSManager.h"

#include "EOSConfig.h"

#include <eos_logging.h>

#include <iostream>
#include <string>

namespace {
    void EOS_CALL handleEOSLogMessage(const EOS_LogMessage* message)
    {
        if (message == nullptr)
        {
            return;
        }

        const char* category = message->Category != nullptr ? message->Category : "EOS";
        const char* text = message->Message != nullptr ? message->Message : "";

        std::cout << "[EOS][" << category << "] " << text << std::endl;
    }
}

EOSManager::EOSManager()
{
    platformHandle = nullptr;
    localUserId = nullptr;

    sdkInitialized = false;
    loginStarted = false;
    loggedIn = false;
}

EOSManager::~EOSManager()
{
    shutdown();
}

bool EOSManager::initialize()
{
    if (sdkInitialized)
    {
        return true;
    }

    EOS_InitializeOptions initializeOptions = {};
    initializeOptions.ApiVersion = EOS_INITIALIZE_API_LATEST;
    initializeOptions.ProductName = EOSConfig::ProductName;
    initializeOptions.ProductVersion = EOSConfig::ProductVersion;

    EOS_EResult initializeResult = EOS_Initialize(&initializeOptions);

    if (initializeResult != EOS_EResult::EOS_Success && initializeResult != EOS_EResult::EOS_AlreadyConfigured)
    {
        std::cout << "EOS_Initialize failed: " << static_cast<int>(initializeResult) << std::endl;
        return false;
    }

    sdkInitialized = true;

    EOS_Logging_SetCallback(&handleEOSLogMessage);
    EOS_Logging_SetLogLevel(EOS_ELogCategory::EOS_LC_ALL_CATEGORIES, EOS_ELogLevel::EOS_LOG_Warning);

    EOS_Platform_Options platformOptions = {};
    platformOptions.ApiVersion = EOS_PLATFORM_OPTIONS_API_LATEST;
    platformOptions.ProductId = EOSConfig::ProductId;
    platformOptions.SandboxId = EOSConfig::SandboxId;
    platformOptions.DeploymentId = EOSConfig::DeploymentId;
    platformOptions.ClientCredentials.ClientId = EOSConfig::ClientId;
    platformOptions.ClientCredentials.ClientSecret = EOSConfig::ClientSecret;
    platformOptions.EncryptionKey = EOSConfig::EncryptionKey;
    platformOptions.bIsServer = EOS_FALSE;

    platformHandle = EOS_Platform_Create(&platformOptions);

    if (platformHandle == nullptr)
    {
        std::cout << "EOS_Platform_Create failed" << std::endl;
        shutdown();
        return false;
    }

    return true;
}

void EOSManager::loginWithDeviceId()
{
    if (platformHandle == nullptr)
    {
        return;
    }

    if (loginStarted || loggedIn)
    {
        return;
    }

    loginStarted = true;

    EOS_HConnect connectHandle = EOS_Platform_GetConnectInterface(platformHandle);

    if (connectHandle == nullptr)
    {
        std::cout << "EOS_Platform_GetConnectInterface failed" << std::endl;
        loginStarted = false;
        return;
    }

    EOS_Connect_CreateDeviceIdOptions options = {};
    options.ApiVersion = EOS_CONNECT_CREATEDEVICEID_API_LATEST;
    options.DeviceModel = "PC";

    EOS_Connect_CreateDeviceId(connectHandle, &options, this, &EOSManager::handleCreateDeviceIdComplete);
}

void EOSManager::startConnectLogin()
{
    EOS_HConnect connectHandle = EOS_Platform_GetConnectInterface(platformHandle);

    if (connectHandle == nullptr)
    {
        std::cout << "EOS_Platform_GetConnectInterface failed" << std::endl;
        loginStarted = false;
        return;
    }

    EOS_Connect_Credentials credentials = {};
    credentials.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
    credentials.Type = EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;
    credentials.Token = nullptr;

    EOS_Connect_UserLoginInfo userLoginInfo = {};
    userLoginInfo.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST;
    userLoginInfo.DisplayName = "BombGamePlayer";

    EOS_Connect_LoginOptions loginOptions = {};
    loginOptions.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
    loginOptions.Credentials = &credentials;
    loginOptions.UserLoginInfo = &userLoginInfo;

    EOS_Connect_Login(connectHandle, &loginOptions, this, &EOSManager::handleConnectLoginComplete);
}

void EOSManager::createConnectUser(EOS_ContinuanceToken continuanceToken)
{
    EOS_HConnect connectHandle = EOS_Platform_GetConnectInterface(platformHandle);

    if (connectHandle == nullptr)
    {
        std::cout << "EOS_Platform_GetConnectInterface failed" << std::endl;
        loginStarted = false;
        return;
    }

    EOS_Connect_CreateUserOptions createUserOptions = {};
    createUserOptions.ApiVersion = EOS_CONNECT_CREATEUSER_API_LATEST;
    createUserOptions.ContinuanceToken = continuanceToken;

    EOS_Connect_CreateUser(connectHandle, &createUserOptions, this, &EOSManager::handleCreateUserComplete);
}

void EOSManager::handleCreateDeviceIdComplete(const EOS_Connect_CreateDeviceIdCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSManager* manager = static_cast<EOSManager*>(data->ClientData);

    if (data->ResultCode == EOS_EResult::EOS_Success)
    {
        manager->startConnectLogin();
        return;
    }

    if (data->ResultCode == EOS_EResult::EOS_DuplicateNotAllowed)
    {
        manager->startConnectLogin();
        return;
    }

    std::cout << "EOS_Connect_CreateDeviceId failed: " << static_cast<int>(data->ResultCode) << std::endl;
    manager->loginStarted = false;
}

void EOSManager::handleConnectLoginComplete(const EOS_Connect_LoginCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSManager* manager = static_cast<EOSManager*>(data->ClientData);

    if (data->ResultCode == EOS_EResult::EOS_Success)
    {
        manager->localUserId = data->LocalUserId;
        manager->loggedIn = true;
        manager->loginStarted = false;

        return;
    }

    if (data->ResultCode == EOS_EResult::EOS_InvalidUser && data->ContinuanceToken != nullptr)
    {
        manager->createConnectUser(data->ContinuanceToken);
        return;
    }

    std::cout << "EOS_Connect_Login failed: " << static_cast<int>(data->ResultCode) << std::endl;
    manager->loginStarted = false;
}

void EOSManager::handleCreateUserComplete(const EOS_Connect_CreateUserCallbackInfo* data)
{
    if (data == nullptr || data->ClientData == nullptr)
    {
        return;
    }

    EOSManager* manager = static_cast<EOSManager*>(data->ClientData);

    if (data->ResultCode == EOS_EResult::EOS_Success)
    {
        manager->localUserId = data->LocalUserId;
        manager->loggedIn = true;
        manager->loginStarted = false;

        return;
    }

    std::cout << "EOS_Connect_CreateUser failed: " << static_cast<int>(data->ResultCode) << std::endl;
    manager->loginStarted = false;
}

void EOSManager::tick()
{
    if (platformHandle == nullptr)
    {
        return;
    }

    EOS_Platform_Tick(platformHandle);
}

void EOSManager::shutdown()
{
    if (platformHandle != nullptr)
    {
        EOS_Platform_Release(platformHandle);
        platformHandle = nullptr;
    }

    if (sdkInitialized)
    {
        EOS_Shutdown();
        sdkInitialized = false;
    }

    localUserId = nullptr;
    loginStarted = false;
    loggedIn = false;
}

bool EOSManager::isInitialized() const
{
    return sdkInitialized && platformHandle != nullptr;
}

bool EOSManager::isLoggedIn() const
{
    return loggedIn && localUserId != nullptr;
}

EOS_HPlatform EOSManager::getPlatformHandle() const
{
    return platformHandle;
}

EOS_ProductUserId EOSManager::getLocalUserId() const
{
    return localUserId;
}
