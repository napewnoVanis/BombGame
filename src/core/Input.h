#ifndef INPUT_H
#define INPUT_H

#include <GLFW/glfw3.h>

#include <string>

class Input {
public:
    static void init(GLFWwindow* window);
    static void endFrame();

    static bool isKeyDown(int key);
    static bool isKeyPressed(int key);
    static bool isMouseButtonDown(int button);
    static bool isMouseButtonPressed(int button);

    static float getMouseDeltaX();
    static float getMouseDeltaY();
    static float getMouseX();
    static float getMouseY();
    static const std::string& getTypedCharacters();
    static void setCursorEnabled(GLFWwindow* window, bool enabled);

private:
    static bool keys[GLFW_KEY_LAST + 1];
    static bool previousKeys[GLFW_KEY_LAST + 1];
    static bool mouseButtons[GLFW_MOUSE_BUTTON_LAST + 1];
    static bool previousMouseButtons[GLFW_MOUSE_BUTTON_LAST + 1];

    static float lastMouseX;
    static float lastMouseY;
    static float mouseDeltaX;
    static float mouseDeltaY;

    static bool firstMouse;
    static std::string typedCharacters;

    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void charCallback(GLFWwindow* window, unsigned int codepoint);
};

#endif
