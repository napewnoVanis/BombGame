#ifndef BOMBGAME_MENUSYSTEM_H
#define BOMBGAME_MENUSYSTEM_H

#include "Button.h"
#include "TextBox.h"
#include "UiRenderer.h"

#include <glm/glm.hpp>

#include <string>

class MenuSystem {
public:
    enum class Screen {
        MainMenu,
        ModeMenu,
        MultiplayerMenu,
        GameOver
    };

    enum class Action {
        None,
        StartBotGame,
        HostMultiplayer,
        JoinMultiplayer,
        StartMultiplayerMatch,
        LeaveMultiplayerLobby,
        ExitGame,
        ReturnToMainMenu
    };

    MenuSystem();

    void setScreen(Screen screen);
    void setGameOverWinner(const std::string& winnerText);
    void setMultiplayerStatus(const std::string& statusText);
    void setLobbyId(const std::string& lobbyId);
    void setRemotePlayerConnected(bool connected);
    Action update(int windowWidth, int windowHeight, float deltaTime);
    void draw(UiRenderer& renderer, int windowWidth, int windowHeight);

    const std::string& getTextBoxText() const;

private:
    enum class MultiplayerScreen {
        Choice,
        Hosting,
        Joining
    };

    Screen screen;
    MultiplayerScreen multiplayerScreen;

    std::string gameOverWinner;
    std::string multiplayerStatus;
    std::string currentLobbyId;
    TextBox multiplayerTextBox;

    bool remotePlayerConnected;

    Button makeCenteredButton(int windowWidth, float y, float width, float height, const std::string& text) const;
    void resetMultiplayerState();

    Action updateMainMenu(int windowWidth, int windowHeight);
    Action updateModeMenu(int windowWidth, int windowHeight);
    Action updateMultiplayerMenu(int windowWidth, int windowHeight, float deltaTime);
    Action updateGameOver(int windowWidth, int windowHeight);

    Action updateMultiplayerChoice(int windowWidth, int windowHeight);
    Action updateMultiplayerHosting(int windowWidth, int windowHeight);
    Action updateMultiplayerJoining(int windowWidth, int windowHeight, float deltaTime);

    void drawMainMenu(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawModeMenu(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawMultiplayerMenu(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawMultiplayerChoice(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawMultiplayerHosting(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawMultiplayerJoining(UiRenderer& renderer, int windowWidth, int windowHeight);
    void drawGameOver(UiRenderer& renderer, int windowWidth, int windowHeight);
};

#endif
