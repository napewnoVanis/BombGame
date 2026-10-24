#include "MenuSystem.h"

MenuSystem::MenuSystem()
{
    screen = Screen::MainMenu;
    multiplayerScreen = MultiplayerScreen::Choice;

    gameOverWinner = "GREEN WON";
    multiplayerStatus = "NOT CONNECTED";
    currentLobbyId = "";
    remotePlayerConnected = false;

    multiplayerTextBox.setPlaceholder("ROOM CODE");
    multiplayerTextBox.setMaxLength(9);
    multiplayerTextBox.setDigitsOnly(true);
    multiplayerTextBox.setActive(false);
}

void MenuSystem::setScreen(Screen screen)
{
    this->screen = screen;

    if (screen == Screen::MultiplayerMenu)
    {
        resetMultiplayerState();
    }

    if (screen != Screen::MultiplayerMenu)
    {
        multiplayerTextBox.setActive(false);
    }
}

void MenuSystem::setGameOverWinner(const std::string& winnerText)
{
    gameOverWinner = winnerText;
    screen = Screen::GameOver;
    multiplayerTextBox.setActive(false);
}

void MenuSystem::setMultiplayerStatus(const std::string& statusText)
{
    multiplayerStatus = statusText;
}

void MenuSystem::setLobbyId(const std::string& lobbyId)
{
    currentLobbyId = lobbyId;
}

void MenuSystem::setRemotePlayerConnected(bool connected)
{
    remotePlayerConnected = connected;
}

MenuSystem::Action MenuSystem::update(int windowWidth, int windowHeight, float deltaTime)
{
    if (screen == Screen::MainMenu)
    {
        return updateMainMenu(windowWidth, windowHeight);
    }

    if (screen == Screen::ModeMenu)
    {
        return updateModeMenu(windowWidth, windowHeight);
    }

    if (screen == Screen::MultiplayerMenu)
    {
        return updateMultiplayerMenu(windowWidth, windowHeight, deltaTime);
    }

    if (screen == Screen::GameOver)
    {
        return updateGameOver(windowWidth, windowHeight);
    }

    return Action::None;
}

void MenuSystem::draw(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    if (screen == Screen::MainMenu)
    {
        drawMainMenu(renderer, windowWidth, windowHeight);
        return;
    }

    if (screen == Screen::ModeMenu)
    {
        drawModeMenu(renderer, windowWidth, windowHeight);
        return;
    }

    if (screen == Screen::MultiplayerMenu)
    {
        drawMultiplayerMenu(renderer, windowWidth, windowHeight);
        return;
    }

    if (screen == Screen::GameOver)
    {
        drawGameOver(renderer, windowWidth, windowHeight);
    }
}

const std::string& MenuSystem::getTextBoxText() const
{
    return multiplayerTextBox.getText();
}

Button MenuSystem::makeCenteredButton(int windowWidth, float y, float width, float height, const std::string& text) const
{
    return Button((float)windowWidth * 0.5f - width * 0.5f, y, width, height, text);
}

void MenuSystem::resetMultiplayerState()
{
    multiplayerScreen = MultiplayerScreen::Choice;
    multiplayerStatus = "NOT CONNECTED";
    currentLobbyId = "";
    remotePlayerConnected = false;
    multiplayerTextBox.setText("");
    multiplayerTextBox.setActive(false);
}

MenuSystem::Action MenuSystem::updateMainMenu(int windowWidth, int windowHeight)
{
    Button playButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.48f, 330.0f, 72.0f, "PLAY");
    Button exitButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.61f, 330.0f, 72.0f, "EXIT");

    if (playButton.isClicked())
    {
        screen = Screen::ModeMenu;
        return Action::None;
    }

    if (exitButton.isClicked())
    {
        return Action::ExitGame;
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateModeMenu(int windowWidth, int windowHeight)
{
    Button botButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.44f, 470.0f, 72.0f, "GAME WITH BOT");
    Button playerButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.57f, 520.0f, 72.0f, "GAME WITH PLAYER");
    Button backButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.70f, 330.0f, 72.0f, "BACK");

    if (botButton.isClicked())
    {
        return Action::StartBotGame;
    }

    if (playerButton.isClicked())
    {
        screen = Screen::MultiplayerMenu;
        resetMultiplayerState();
        return Action::None;
    }

    if (backButton.isClicked())
    {
        screen = Screen::MainMenu;
        multiplayerTextBox.setActive(false);
        return Action::None;
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateMultiplayerMenu(int windowWidth, int windowHeight, float deltaTime)
{
    if (multiplayerScreen == MultiplayerScreen::Choice)
    {
        multiplayerTextBox.setActive(false);
        return updateMultiplayerChoice(windowWidth, windowHeight);
    }

    if (multiplayerScreen == MultiplayerScreen::Hosting)
    {
        multiplayerTextBox.setActive(false);
        return updateMultiplayerHosting(windowWidth, windowHeight);
    }

    if (multiplayerScreen == MultiplayerScreen::Joining)
    {
        return updateMultiplayerJoining(windowWidth, windowHeight, deltaTime);
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateMultiplayerChoice(int windowWidth, int windowHeight)
{
    Button hostButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.41f, 420.0f, 72.0f, "CREATE GAME");
    Button joinButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.54f, 420.0f, 72.0f, "JOIN GAME");
    Button backButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.67f, 330.0f, 72.0f, "BACK");

    if (hostButton.isClicked())
    {
        multiplayerScreen = MultiplayerScreen::Hosting;
        multiplayerStatus = "CREATING ROOM";
        currentLobbyId = "";
        remotePlayerConnected = false;
        multiplayerTextBox.setActive(false);
        return Action::HostMultiplayer;
    }

    if (joinButton.isClicked())
    {
        multiplayerScreen = MultiplayerScreen::Joining;
        multiplayerStatus = "ENTER ROOM CODE";
        currentLobbyId = "";
        remotePlayerConnected = false;
        multiplayerTextBox.setText("");
        multiplayerTextBox.setActive(true);
        return Action::None;
    }

    if (backButton.isClicked())
    {
        screen = Screen::ModeMenu;
        resetMultiplayerState();
        return Action::None;
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateMultiplayerHosting(int windowWidth, int windowHeight)
{
    Button backButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.78f, 330.0f, 68.0f, "BACK");
    Button startButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.66f, 330.0f, 68.0f, "START");

    if (remotePlayerConnected && startButton.isClicked())
    {
        return Action::StartMultiplayerMatch;
    }

    if (backButton.isClicked())
    {
        resetMultiplayerState();
        return Action::LeaveMultiplayerLobby;
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateMultiplayerJoining(int windowWidth, int windowHeight, float deltaTime)
{
    bool joinedRoom = !currentLobbyId.empty();
    float textBoxWidth = 430.0f;
    float textBoxHeight = 64.0f;
    float textBoxX = (float)windowWidth * 0.5f - textBoxWidth * 0.5f;
    float textBoxY = (float)windowHeight * 0.43f;

    multiplayerTextBox.setBounds(textBoxX, textBoxY, textBoxWidth, textBoxHeight);

    if (!joinedRoom)
    {
        multiplayerTextBox.setActive(true);
        multiplayerTextBox.update(deltaTime);
    }
    else
    {
        multiplayerTextBox.setActive(false);
    }

    Button connectButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.59f, 380.0f, 68.0f, "CONNECT");
    Button backButton = makeCenteredButton(windowWidth, joinedRoom ? (float)windowHeight * 0.72f : (float)windowHeight * 0.70f, 330.0f, 68.0f, "BACK");

    if (!joinedRoom && connectButton.isClicked())
    {
        multiplayerTextBox.setActive(false);
        return Action::JoinMultiplayer;
    }

    if (backButton.isClicked())
    {
        resetMultiplayerState();
        return Action::LeaveMultiplayerLobby;
    }

    return Action::None;
}

MenuSystem::Action MenuSystem::updateGameOver(int windowWidth, int windowHeight)
{
    Button menuButton = makeCenteredButton(windowWidth, (float)windowHeight * 0.78f, 430.0f, 72.0f, "MAIN MENU");

    if (menuButton.isClicked())
    {
        screen = Screen::MainMenu;
        return Action::ReturnToMainMenu;
    }

    return Action::None;
}

void MenuSystem::drawMainMenu(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    renderer.drawRect(0.0f, 0.0f, (float)windowWidth, (float)windowHeight, glm::vec4(0.015f, 0.018f, 0.030f, 1.0f));
    renderer.drawCenteredText("BOMBGAME", (float)windowWidth * 0.5f, (float)windowHeight * 0.25f, 1.45f, glm::vec4(1.0f));

    makeCenteredButton(windowWidth, (float)windowHeight * 0.48f, 330.0f, 72.0f, "PLAY").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.61f, 330.0f, 72.0f, "EXIT").draw(renderer);
}

void MenuSystem::drawModeMenu(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    renderer.drawRect(0.0f, 0.0f, (float)windowWidth, (float)windowHeight, glm::vec4(0.015f, 0.018f, 0.030f, 1.0f));
    renderer.drawCenteredText("SELECT MODE", (float)windowWidth * 0.5f, (float)windowHeight * 0.23f, 1.05f, glm::vec4(1.0f));

    makeCenteredButton(windowWidth, (float)windowHeight * 0.44f, 470.0f, 72.0f, "GAME WITH BOT").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.57f, 520.0f, 72.0f, "GAME WITH PLAYER").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.70f, 330.0f, 72.0f, "BACK").draw(renderer);
}

void MenuSystem::drawMultiplayerMenu(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    renderer.drawRect(0.0f, 0.0f, (float)windowWidth, (float)windowHeight, glm::vec4(0.015f, 0.018f, 0.030f, 1.0f));
    renderer.drawCenteredText("MULTIPLAYER", (float)windowWidth * 0.5f, (float)windowHeight * 0.18f, 1.05f, glm::vec4(1.0f));

    if (multiplayerScreen == MultiplayerScreen::Choice)
    {
        drawMultiplayerChoice(renderer, windowWidth, windowHeight);
        return;
    }

    if (multiplayerScreen == MultiplayerScreen::Hosting)
    {
        drawMultiplayerHosting(renderer, windowWidth, windowHeight);
        return;
    }

    if (multiplayerScreen == MultiplayerScreen::Joining)
    {
        drawMultiplayerJoining(renderer, windowWidth, windowHeight);
    }
}

void MenuSystem::drawMultiplayerChoice(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    makeCenteredButton(windowWidth, (float)windowHeight * 0.41f, 420.0f, 72.0f, "CREATE GAME").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.54f, 420.0f, 72.0f, "JOIN GAME").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.67f, 330.0f, 72.0f, "BACK").draw(renderer);
}

void MenuSystem::drawMultiplayerHosting(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    renderer.drawCenteredText("WAITING", (float)windowWidth * 0.5f, (float)windowHeight * 0.30f, 0.82f, glm::vec4(1.0f));

    if (!currentLobbyId.empty())
    {
        renderer.drawCenteredText("ROOM CODE", (float)windowWidth * 0.5f, (float)windowHeight * 0.40f, 0.55f, glm::vec4(0.85f, 0.90f, 1.0f, 1.0f));
        renderer.drawCenteredText(currentLobbyId, (float)windowWidth * 0.5f, (float)windowHeight * 0.46f, 0.65f, glm::vec4(0.85f, 0.90f, 1.0f, 1.0f));
    }

    if (remotePlayerConnected)
    {
        renderer.drawCenteredText("PLAYER CONNECTED", (float)windowWidth * 0.5f, (float)windowHeight * 0.56f, 0.55f, glm::vec4(1.0f));
        makeCenteredButton(windowWidth, (float)windowHeight * 0.66f, 330.0f, 68.0f, "START").draw(renderer);
    }
    else
    {
        renderer.drawCenteredText(multiplayerStatus, (float)windowWidth * 0.5f, (float)windowHeight * 0.56f, 0.55f, glm::vec4(1.0f));
    }

    makeCenteredButton(windowWidth, (float)windowHeight * 0.78f, 330.0f, 68.0f, "BACK").draw(renderer);
}

void MenuSystem::drawMultiplayerJoining(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    bool joinedRoom = !currentLobbyId.empty();

    if (joinedRoom)
    {
        renderer.drawCenteredText("WAITING FOR HOST", (float)windowWidth * 0.5f, (float)windowHeight * 0.34f, 0.70f, glm::vec4(1.0f));
        renderer.drawCenteredText("ROOM CODE", (float)windowWidth * 0.5f, (float)windowHeight * 0.44f, 0.55f, glm::vec4(0.85f, 0.90f, 1.0f, 1.0f));
        renderer.drawCenteredText(currentLobbyId, (float)windowWidth * 0.5f, (float)windowHeight * 0.50f, 0.65f, glm::vec4(0.85f, 0.90f, 1.0f, 1.0f));
        renderer.drawCenteredText(multiplayerStatus, (float)windowWidth * 0.5f, (float)windowHeight * 0.60f, 0.55f, glm::vec4(1.0f));
        makeCenteredButton(windowWidth, (float)windowHeight * 0.72f, 330.0f, 68.0f, "BACK").draw(renderer);
        return;
    }

    renderer.drawCenteredText("ENTER ROOM CODE", (float)windowWidth * 0.5f, (float)windowHeight * 0.32f, 0.62f, glm::vec4(1.0f));
    multiplayerTextBox.draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.59f, 380.0f, 68.0f, "CONNECT").draw(renderer);
    makeCenteredButton(windowWidth, (float)windowHeight * 0.70f, 330.0f, 68.0f, "BACK").draw(renderer);
}

void MenuSystem::drawGameOver(UiRenderer& renderer, int windowWidth, int windowHeight)
{
    renderer.drawRect(0.0f, 0.0f, (float)windowWidth, (float)windowHeight, glm::vec4(0.0f, 0.0f, 0.0f, 0.32f));
    renderer.drawCenteredText(gameOverWinner, (float)windowWidth * 0.5f, (float)windowHeight * 0.42f, 1.35f, glm::vec4(1.0f));
    makeCenteredButton(windowWidth, (float)windowHeight * 0.78f, 430.0f, 72.0f, "MAIN MENU").draw(renderer);
}
