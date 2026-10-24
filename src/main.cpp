

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <exception>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>

#include "core/Input.h"
#include "game/Player.h"
#include "game/Arena.h"
#include "game/LightPoint.h"
#include "game/CollisionSystem.h"
#include "game/Bot.h"
#include "game/FirstPersonHands.h"
#include "game/BombManager.h"
#include "graphics/MainShader.h"
#include "graphics/SkyBox.h"
#include "ui/UiRenderer.h"
#include "ui/MenuSystem.h"
#include "network/EOSManager.h"
#include "network/EOSLobbyManager.h"
#include "network/EOSP2PTransport.h"
#include "network/RemotePlayer.h"
#include "network/NetworkGameManager.h"

const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;

const char* DEFAULT_WINDOW_TITLE = "BombGame";

int windowWidth = WINDOW_WIDTH;
int windowHeight = WINDOW_HEIGHT;
int framebufferWidth = WINDOW_WIDTH;
int framebufferHeight = WINDOW_HEIGHT;
int viewportX = 0;
int viewportY = 0;
int viewportWidth = WINDOW_WIDTH;
int viewportHeight = WINDOW_HEIGHT;
GLFWcursorposfun originalCursorPositionCallback = nullptr;

enum class GameState {
    MainMenu,
    PlayingBot,
    PlayingMultiplayer,
    GameOver
};

Player player;

MainShader mainShader;
Arena arena;
SkyBox skyBox;
CollisionSystem collisionSystem;
Bot bot;
FirstPersonHands firstPersonHands;
BombManager bombManager;
UiRenderer uiRenderer;
MenuSystem menuSystem;
EOSManager eosManager;
EOSLobbyManager eosLobbyManager;
EOSP2PTransport eosP2PTransport;
NetworkGameManager networkGameManager;
RemotePlayer remotePlayer;


LightPoint moonLight;

std::vector<PointLight> lights;

GameState gameState = GameState::MainMenu;

float deltaTime = 0.0f;
float lastFrameTime = 0.0f;

bool debugTitleWasShown = false;
bool cursorEnabled = false;

void error_callback(int error, const char* description)
{
    fputs(description, stderr);
}

void updateWindowDimensions(GLFWwindow* window)
{
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

    if (windowWidth < 1)
    {
        windowWidth = 1;
    }

    if (windowHeight < 1)
    {
        windowHeight = 1;
    }

    if (framebufferWidth < 1)
    {
        framebufferWidth = 1;
    }

    if (framebufferHeight < 1)
    {
        framebufferHeight = 1;
    }

    if ((long long)framebufferWidth * WINDOW_HEIGHT > (long long)framebufferHeight * WINDOW_WIDTH)
    {
        viewportHeight = framebufferHeight;
        viewportWidth = framebufferHeight * WINDOW_WIDTH / WINDOW_HEIGHT;
    }
    else
    {
        viewportWidth = framebufferWidth;
        viewportHeight = framebufferWidth * WINDOW_HEIGHT / WINDOW_WIDTH;
    }

    if (viewportWidth < 1)
    {
        viewportWidth = 1;
    }

    if (viewportHeight < 1)
    {
        viewportHeight = 1;
    }

    viewportX = (framebufferWidth - viewportWidth) / 2;
    viewportY = (framebufferHeight - viewportHeight) / 2;
}

void letterboxCursorPositionCallback(GLFWwindow* window, double x, double y)
{
    if (originalCursorPositionCallback == nullptr)
    {
        return;
    }

    if (!cursorEnabled)
    {
        originalCursorPositionCallback(window, x, y);
        return;
    }

    updateWindowDimensions(window);

    double pixelX = x * (double)framebufferWidth / (double)windowWidth;
    double pixelY = y * (double)framebufferHeight / (double)windowHeight;
    double virtualX = (pixelX - (double)viewportX) * (double)WINDOW_WIDTH / (double)viewportWidth;
    double top = (double)framebufferHeight - (double)viewportY - (double)viewportHeight;
    double virtualY = (pixelY - top) * (double)WINDOW_HEIGHT / (double)viewportHeight;

    originalCursorPositionCallback(window, virtualX, virtualY);
}

void setCursorEnabled(GLFWwindow* window, bool enabled)
{
    if (cursorEnabled == enabled)
    {
        return;
    }

    cursorEnabled = enabled;
    Input::setCursorEnabled(window, enabled);

    if (enabled && originalCursorPositionCallback != nullptr)
    {
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(window, &x, &y);
        letterboxCursorPositionCallback(window, x, y);
    }
}

void initMoonLight()
{
    moonLight.loadDebugModel();
    moonLight.setPosition(glm::vec3(0.0f, 100.0f, 0.0f));
    moonLight.setColor(glm::vec3(0.55f, 0.65f, 1.0f));
    moonLight.setPower(2000.0f);
    moonLight.setEnabled(true);
    moonLight.setDebugBlockSize(1.5f);
    moonLight.setDebugColor(glm::vec4(0.35f, 0.55f, 1.0f, 1.0f));
}

void updateLights()
{
    lights.clear();

    if (moonLight.isEnabled())
    {
        lights.push_back(moonLight.getPointLight());
    }

    std::vector<PointLight> arenaLights = arena.getLights();

    for (const PointLight& light : arenaLights)
    {
        lights.push_back(light);
    }

    std::vector<PointLight> bombLights = bombManager.getLights();

    for (const PointLight& light : bombLights)
    {
        lights.push_back(light);
    }
}

std::string createDebugTitle()
{
    glm::vec3 position = player.getPosition();
    glm::vec3 velocity = player.getVelocity();

    std::stringstream title;
    title << std::fixed << std::setprecision(2);
    title << "BombGame | DEBUG" << " | Pos: " << "X=" << position.x << " Y=" << position.y << " Z=" << position.z << " | Vel: " << "X=" << velocity.x << " Y=" << velocity.y << " Z=" << velocity.z << " | Bot animation: " << bot.getAnimationStateName() << " | Bot AI: " << bot.getAIStateName();

    return title.str();
}

void updateDebugWindowTitle(GLFWwindow* window)
{
    if (gameState != GameState::PlayingBot && gameState != GameState::PlayingMultiplayer)
    {
        if (debugTitleWasShown)
        {
            glfwSetWindowTitle(window, DEFAULT_WINDOW_TITLE);
            debugTitleWasShown = false;
        }

        return;
    }

    if (player.getDebugMode())
    {
        std::string title = createDebugTitle();
        glfwSetWindowTitle(window, title.c_str());
        debugTitleWasShown = true;
        return;
    }

    if (debugTitleWasShown)
    {
        glfwSetWindowTitle(window, DEFAULT_WINDOW_TITLE);
        debugTitleWasShown = false;
    }
}

void updateDebugBotAnimation()
{
    if (!player.getDebugMode())
    {
        return;
    }

    if (Input::isKeyDown(GLFW_KEY_1))
    {
        bot.setAnimationState(PlayerAnimationState::Idle);
    }

    if (Input::isKeyDown(GLFW_KEY_2))
    {
        bot.setAnimationState(PlayerAnimationState::Run);
    }

    if (Input::isKeyDown(GLFW_KEY_3))
    {
        bot.setAnimationState(PlayerAnimationState::Jump);
    }

    if (Input::isKeyDown(GLFW_KEY_4))
    {
        bot.setAnimationState(PlayerAnimationState::Crouch);
    }

    if (Input::isKeyDown(GLFW_KEY_5))
    {
        bot.setAnimationState(PlayerAnimationState::CrouchWalk);
    }
}

void drawDebugLights(const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition)
{
    if (!player.getDebugMode() || gameState != GameState::PlayingBot)
    {
        return;
    }

    moonLight.drawDebug(mainShader, P, V, cameraPosition, lights);
    arena.drawDebugLights(mainShader, P, V, cameraPosition, lights);
}

void drawLoadingScreen(GLFWwindow* window)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    updateWindowDimensions(window);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    uiRenderer.begin(WINDOW_WIDTH, WINDOW_HEIGHT);

    std::string text = "Loading...";
    float scale = 1.5f;
    float padding = 32.0f;
    float x = (float)WINDOW_WIDTH - uiRenderer.measureTextWidth(text, scale) - padding;
    float y = (float)WINDOW_HEIGHT - uiRenderer.getLineHeight(scale) - padding;

    uiRenderer.drawText(text, x, y, scale, glm::vec4(1.0f));
    uiRenderer.end();

    glfwSwapBuffers(window);
    glfwPollEvents();
    glFinish();

    glClearColor(0.01f, 0.015f, 0.04f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void resetMatch()
{
    arena.generate();
    collisionSystem.setArena(&arena);

    player.setPosition(arena.getPlayerOneSpawn());
    player.resetView();

    bot.reset(arena.getPlayerTwoFeetSpawn(), arena.getPlayerOneFeetSpawn());
    bombManager.reset();

    updateLights();
}

void startBotGame(GLFWwindow* window)
{
    drawLoadingScreen(window);
    firstPersonHands.setTeamTexture("assets/textures/player/team.png");
    resetMatch();
    lastFrameTime = (float)glfwGetTime();
    gameState = GameState::PlayingBot;
    setCursorEnabled(window, false);
}

void returnToMainMenu(GLFWwindow* window)
{
    bombManager.reset();
    menuSystem.setScreen(MenuSystem::Screen::MainMenu);
    gameState = GameState::MainMenu;
    setCursorEnabled(window, true);
    eosP2PTransport.clearRemoteUser();
    eosLobbyManager.leaveLobby();
    networkGameManager.reset();
}

void showGameOver(GLFWwindow* window, const std::string& winnerText)
{
    menuSystem.setGameOverWinner(winnerText);
    gameState = GameState::GameOver;
    setCursorEnabled(window, true);
    updateDebugWindowTitle(window);
}

void handleMenuAction(GLFWwindow* window, MenuSystem::Action action)
{
    if (action == MenuSystem::Action::StartBotGame)
    {
        startBotGame(window);
        return;
    }

    if (action == MenuSystem::Action::ExitGame)
    {
        glfwSetWindowShouldClose(window, true);
        return;
    }

    if (action == MenuSystem::Action::ReturnToMainMenu)
    {
        returnToMainMenu(window);
        return;
    }

    if (action == MenuSystem::Action::HostMultiplayer)
    {
        if (!eosManager.isLoggedIn())
        {
            menuSystem.setMultiplayerStatus("EOS LOGIN REQUIRED");
            return;
        }

        networkGameManager.beginHostLobby();
        eosLobbyManager.createLobby();
        return;
    }

    if (action == MenuSystem::Action::JoinMultiplayer)
    {
        if (!eosManager.isLoggedIn())
        {
            menuSystem.setMultiplayerStatus("EOS LOGIN REQUIRED");
            return;
        }

        networkGameManager.beginClientLobby();
        eosLobbyManager.joinLobbyById(menuSystem.getTextBoxText());
        return;
    }

    if (action == MenuSystem::Action::StartMultiplayerMatch)
    {
        if (!networkGameManager.shouldStartHostMatch())
        {
            if (eosLobbyManager.hasRemoteUser())
            {
                menuSystem.setMultiplayerStatus("CONNECTING P2P");
            }
            else
            {
                menuSystem.setMultiplayerStatus("WAITING FOR PLAYER");
            }
            return;
        }

        drawLoadingScreen(window);
        firstPersonHands.setTeamTexture("assets/textures/player/team.png");
        networkGameManager.startHostMatch(arena, collisionSystem, player, bombManager, remotePlayer);

        if (networkGameManager.isMatchStarted())
        {
            gameState = GameState::PlayingMultiplayer;
            setCursorEnabled(window, false);
            lastFrameTime = (float)glfwGetTime();
            updateLights();
        }

        return;
    }

    if (action == MenuSystem::Action::LeaveMultiplayerLobby)
    {
        eosP2PTransport.clearRemoteUser();
        eosLobbyManager.leaveLobby();
        networkGameManager.reset();
        return;
    }
}


void updateMenu(GLFWwindow* window)
{
    setCursorEnabled(window, true);

    if (Input::isKeyDown(GLFW_KEY_ESCAPE))
    {
        glfwSetWindowShouldClose(window, true);
        return;
    }

    MenuSystem::Action action = menuSystem.update(WINDOW_WIDTH, WINDOW_HEIGHT, deltaTime);
    handleMenuAction(window, action);
}

void updatePlayingBot(GLFWwindow* window)
{
    setCursorEnabled(window, false);

    if (Input::isKeyDown(GLFW_KEY_ESCAPE))
    {
        glfwSetWindowShouldClose(window, true);
    }

    bool botWasAlive = bot.isAlive();

    player.Update(deltaTime, collisionSystem);
    bombManager.update(deltaTime, arena, player, bot);

    if (bombManager.hasPlayerBeenHit())
    {
        bombManager.clearPlayerHit();
        updateLights();
        showGameOver(window, "RED WON");
        return;
    }

    if (botWasAlive && !bot.isAlive())
    {
        updateLights();
        showGameOver(window, "GREEN WON");
        return;
    }

    if (player.getDebugMode())
    {
        updateDebugBotAnimation();
        if (bot.isAlive())
        {
            bot.update(deltaTime);
        }
    }
    else
    {
        if (bot.isAlive())
        {
            bot.updateAI(deltaTime, collisionSystem, bombManager, player, arena);
        }
    }

    updateLights();
    updateDebugWindowTitle(window);
}

void updatePlayingMultiplayer(GLFWwindow* window)
{
    setCursorEnabled(window, false);

    if (Input::isKeyDown(GLFW_KEY_ESCAPE))
    {
        glfwSetWindowShouldClose(window, true);
        return;
    }

    player.Update(deltaTime, collisionSystem);
    networkGameManager.update(deltaTime, arena, collisionSystem, player, bombManager, remotePlayer);
    remotePlayer.update(deltaTime);

    updateLights();
    updateDebugWindowTitle(window);
}

void initOpenGLProgram(GLFWwindow* window)
{
    glClearColor(0.01f, 0.015f, 0.04f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    Input::init(window);
    originalCursorPositionCallback = glfwSetCursorPosCallback(window, letterboxCursorPositionCallback);
    cursorEnabled = false;

    uiRenderer.load("assets/fonts/font.png", "assets/fonts/font.fnt");
    drawLoadingScreen(window);

    mainShader.load();

    skyBox.load();
    skyBox.setScale(180.0f);
    skyBox.setRotationY(0.0f);

    arena.generate();
    collisionSystem.setArena(&arena);

    player.setPosition(arena.getPlayerOneSpawn());

    bot.load();
    bot.reset(arena.getPlayerTwoFeetSpawn(), arena.getPlayerOneFeetSpawn());

    firstPersonHands.load();
    bombManager.load();
    bombManager.reset();

    initMoonLight();

    updateLights();
    menuSystem.setScreen(MenuSystem::Screen::MainMenu);
    gameState = GameState::MainMenu;
    setCursorEnabled(window, true);
    updateDebugWindowTitle(window);
    if (eosManager.initialize())
    {
        eosManager.loginWithDeviceId();
        eosLobbyManager.initialize(&eosManager);
        eosP2PTransport.initialize(&eosManager);
        networkGameManager.initialize(&eosP2PTransport, &eosLobbyManager);
    }
}
void updateNetwork(GLFWwindow* window)
{
    if (eosLobbyManager.isInLobby())
    {
        eosLobbyManager.refreshMembers();
        menuSystem.setMultiplayerStatus(eosLobbyManager.getStatusText());
        menuSystem.setLobbyId(eosLobbyManager.getLobbyId());
    }
    else
    {
        menuSystem.setMultiplayerStatus(eosLobbyManager.getStatusText());
        menuSystem.setLobbyId("");
    }

    bool remotePlayerReady = eosLobbyManager.hasRemoteUser();

    if (networkGameManager.getRole() == MultiplayerRole::Host)
    {
        remotePlayerReady = remotePlayerReady && networkGameManager.isP2PHandshakeComplete();
    }

    if (eosLobbyManager.hasRemoteUser() && !networkGameManager.isP2PHandshakeComplete() && gameState != GameState::PlayingMultiplayer)
    {
        menuSystem.setMultiplayerStatus("CONNECTING P2P");
    }

    menuSystem.setRemotePlayerConnected(remotePlayerReady);

    if (eosLobbyManager.hasRemoteUser())
    {
        eosP2PTransport.setRemoteUser(eosLobbyManager.getRemoteUserId());
    }

    if (eosLobbyManager.isInLobby() && gameState != GameState::PlayingMultiplayer)
    {
        networkGameManager.update(deltaTime, arena, collisionSystem, player, bombManager, remotePlayer);
    }
    else
    {
        eosP2PTransport.update();
    }


    if (networkGameManager.consumeMatchStartedEvent())
    {
        firstPersonHands.setTeamTexture(networkGameManager.getLocalPlayerId() == 1 ? "assets/textures/player/team2.png" : "assets/textures/player/team.png");
        gameState = GameState::PlayingMultiplayer;
        setCursorEnabled(window, false);
        lastFrameTime = (float)glfwGetTime();
        updateLights();
    }

    std::string winnerText;

    if (networkGameManager.consumeGameOverEvent(winnerText))
    {
        updateLights();
        showGameOver(window, winnerText);
    }

    if (networkGameManager.shouldLeaveLobby())
    {
        eosP2PTransport.clearRemoteUser();
        eosLobbyManager.leaveLobby();
        networkGameManager.markLobbyLeft();
    }
}

void freeOpenGLProgram(GLFWwindow* window)
{
    eosP2PTransport.shutdown();
    eosLobbyManager.shutdown();
    eosManager.shutdown();
}

void updateGame(GLFWwindow* window)
{
    if (gameState == GameState::PlayingBot)
    {
        updatePlayingBot(window);
        return;
    }

    if (gameState == GameState::PlayingMultiplayer)
    {
        updatePlayingMultiplayer(window);
        return;
    }

    updateMenu(window);
}

void prepareWorldRender()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glActiveTexture(GL_TEXTURE0);
}

void drawGameWorld(const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, bool drawFirstPerson)
{
    prepareWorldRender();
    skyBox.draw(mainShader, P, V, cameraPosition);

    prepareWorldRender();
    arena.draw(mainShader, P, V, cameraPosition, lights);
    bombManager.drawWorldBombs(mainShader, P, V, cameraPosition, lights);

    if (bot.isAlive())
    {
        bot.draw(mainShader, P, V, cameraPosition, lights);
    }

    drawDebugLights(P, V, cameraPosition);

    if (drawFirstPerson && !player.getDebugMode())
    {
        bombManager.drawFirstPersonHeldBomb(mainShader, P, V, cameraPosition, lights);
        firstPersonHands.draw(mainShader, P, V, cameraPosition, lights);
    }
}

void drawPlayingBot()
{
    glm::mat4 P = glm::perspective(glm::radians(70.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.01f, 300.0f);
    glm::mat4 V = player.getCamera().getViewMatrix();
    glm::vec3 cameraPosition = player.getCamera().getPosition();

    drawGameWorld(P, V, cameraPosition, true);
}

void drawPlayingMultiplayer()
{
    glm::mat4 P = glm::perspective(glm::radians(70.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.01f, 300.0f);
    glm::mat4 V = player.getCamera().getViewMatrix();
    glm::vec3 cameraPosition = player.getCamera().getPosition();
    int localHolderId = networkGameManager.getLocalPlayerId();

    prepareWorldRender();
    skyBox.draw(mainShader, P, V, cameraPosition);

    prepareWorldRender();
    arena.draw(mainShader, P, V, cameraPosition, lights);
    bombManager.drawWorldBombsExceptHolder(localHolderId, mainShader, P, V, cameraPosition, lights);
    remotePlayer.draw(mainShader, P, V, cameraPosition, lights);

    if (!player.getDebugMode())
    {
        firstPersonHands.setTeamTexture(localHolderId == 1 ? "assets/textures/player/team2.png" : "assets/textures/player/team.png");
        bombManager.drawFirstPersonHeldBombForHolder(localHolderId, mainShader, P, V, cameraPosition, lights);
        firstPersonHands.draw(mainShader, P, V, cameraPosition, lights);
    }
}

void drawGameOverScene()
{
    glm::vec3 cameraPosition = glm::vec3(-28.0f, 19.0f, -28.0f);
    glm::mat4 P = glm::perspective(glm::radians(62.0f), (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT, 0.01f, 300.0f);
    glm::mat4 V = glm::lookAt(cameraPosition, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    drawGameWorld(P, V, cameraPosition, false);
}

void drawMenuUi()
{
    uiRenderer.begin(WINDOW_WIDTH, WINDOW_HEIGHT);
    menuSystem.draw(uiRenderer, WINDOW_WIDTH, WINDOW_HEIGHT);
    uiRenderer.end();
}

void drawScene(GLFWwindow* window)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_SCISSOR_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(0.01f, 0.015f, 0.04f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    if (gameState == GameState::PlayingBot)
    {
        drawPlayingBot();
    }
    else if (gameState == GameState::PlayingMultiplayer)
    {
        drawPlayingMultiplayer();
    }
    else if (gameState == GameState::GameOver)
    {
        drawGameOverScene();
    }

    if (gameState != GameState::PlayingBot && gameState != GameState::PlayingMultiplayer)
    {
        drawMenuUi();
    }

    glfwSwapBuffers(window);
}

int main(void)
{
    GLFWwindow* window;

    glfwSetErrorCallback(error_callback);

    if (!glfwInit())
    {
        fprintf(stderr, "Error: failed to initialize GLFW\n");
        exit(EXIT_FAILURE);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, DEFAULT_WINDOW_TITLE, NULL, NULL);

    if (!window)
    {
        fprintf(stderr, "Error: failed to create window\n");
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);

    updateWindowDimensions(window);
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        fprintf(stderr, "Error: failed to initialize GLEW\n");
        glfwTerminate();
        exit(EXIT_FAILURE);
    }

    try
    {
        initOpenGLProgram(window);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;

        glfwDestroyWindow(window);
        glfwTerminate();

        exit(EXIT_FAILURE);
    }

    lastFrameTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window))
    {
        float currentFrameTime = (float)glfwGetTime();

        deltaTime = currentFrameTime - lastFrameTime;
        lastFrameTime = currentFrameTime;

        if (deltaTime > 0.05f)
        {
            deltaTime = 0.05f;
        }

        glfwPollEvents();
        updateWindowDimensions(window);
        eosManager.tick();
        updateNetwork(window);
        updateGame(window);
        drawScene(window);

        Input::endFrame();
    }
    eosManager.shutdown();
    freeOpenGLProgram(window);

    glfwDestroyWindow(window);
    glfwTerminate();

    exit(EXIT_SUCCESS);
}
