#include "Input.h"

bool Input::keys[GLFW_KEY_LAST + 1] = {};
bool Input::previousKeys[GLFW_KEY_LAST + 1] = {};
bool Input::mouseButtons[GLFW_MOUSE_BUTTON_LAST + 1] = {};
bool Input::previousMouseButtons[GLFW_MOUSE_BUTTON_LAST + 1] = {};

float Input::lastMouseX = 0.0f;
float Input::lastMouseY = 0.0f;
float Input::mouseDeltaX = 0.0f;
float Input::mouseDeltaY = 0.0f;

bool Input::firstMouse = true;
std::string Input::typedCharacters = "";

void Input::init(GLFWwindow* window)
{
    glfwSetKeyCallback(window, keyCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCharCallback(window, charCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Input::endFrame()
{
    mouseDeltaX = 0.0f;
    mouseDeltaY = 0.0f;
    typedCharacters.clear();

    for (int i = 0; i <= GLFW_MOUSE_BUTTON_LAST; i++)
    {
        previousMouseButtons[i] = mouseButtons[i];
    }

    for (int i = 0; i <= GLFW_KEY_LAST; i++)
    {
        previousKeys[i] = keys[i];
    }
}

bool Input::isKeyDown(int key)
{
    if (key < 0 || key > GLFW_KEY_LAST)
    {
        return false;
    }

    return keys[key];
}

bool Input::isKeyPressed(int key)
{
    if (key < 0 || key > GLFW_KEY_LAST)
    {
        return false;
    }

    return keys[key] && !previousKeys[key];
}

bool Input::isMouseButtonDown(int button)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
    {
        return false;
    }

    return mouseButtons[button];
}

bool Input::isMouseButtonPressed(int button)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
    {
        return false;
    }

    return mouseButtons[button] && !previousMouseButtons[button];
}

float Input::getMouseDeltaX()
{
    return mouseDeltaX;
}

float Input::getMouseDeltaY()
{
    return mouseDeltaY;
}

float Input::getMouseX()
{
    return lastMouseX;
}

float Input::getMouseY()
{
    return lastMouseY;
}

const std::string& Input::getTypedCharacters()
{
    return typedCharacters;
}

void Input::setCursorEnabled(GLFWwindow* window, bool enabled)
{
    glfwSetInputMode(window, GLFW_CURSOR, enabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    firstMouse = true;
    mouseDeltaX = 0.0f;
    mouseDeltaY = 0.0f;
}

void Input::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key < 0 || key > GLFW_KEY_LAST)
    {
        return;
    }

    if (action == GLFW_PRESS || action == GLFW_REPEAT)
    {
        keys[key] = true;
    }

    if (action == GLFW_RELEASE)
    {
        keys[key] = false;
    }
}

void Input::mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastMouseX = (float)xpos;
        lastMouseY = (float)ypos;
        firstMouse = false;
    }

    mouseDeltaX += (float)xpos - lastMouseX;
    mouseDeltaY += lastMouseY - (float)ypos;

    lastMouseX = (float)xpos;
    lastMouseY = (float)ypos;
}

void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
    {
        return;
    }

    if (action == GLFW_PRESS)
    {
        mouseButtons[button] = true;
    }

    if (action == GLFW_RELEASE)
    {
        mouseButtons[button] = false;
    }
}

void Input::charCallback(GLFWwindow* window, unsigned int codepoint)
{
    if (codepoint < 32 || codepoint > 126)
    {
        return;
    }

    char character = (char)codepoint;

    if (!typedCharacters.empty() && typedCharacters.back() == character)
    {
        return;
    }

    typedCharacters.push_back(character);
}
