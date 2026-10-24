#include "Button.h"

#include "../core/Input.h"

#include <GLFW/glfw3.h>

Button::Button()
{
    x = 0.0f;
    y = 0.0f;
    width = 0.0f;
    height = 0.0f;
    text = "";
    enabled = true;
}

Button::Button(float x, float y, float width, float height, const std::string& text)
{
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    this->text = text;
    enabled = true;
}

void Button::setBounds(float x, float y, float width, float height)
{
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
}

void Button::setText(const std::string& text)
{
    this->text = text;
}

void Button::setEnabled(bool enabled)
{
    this->enabled = enabled;
}

bool Button::containsMouse() const
{
    float mouseX = Input::getMouseX();
    float mouseY = Input::getMouseY();

    return mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height;
}

bool Button::isClicked() const
{
    return enabled && containsMouse() && Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT);
}

bool Button::getEnabled() const
{
    return enabled;
}

float Button::getX() const
{
    return x;
}

float Button::getY() const
{
    return y;
}

float Button::getWidth() const
{
    return width;
}

float Button::getHeight() const
{
    return height;
}

const std::string& Button::getText() const
{
    return text;
}

void Button::draw(UiRenderer& renderer) const
{
    bool hovered = enabled && containsMouse();
    glm::vec4 background = hovered ? glm::vec4(0.32f, 0.36f, 0.44f, 0.92f) : glm::vec4(0.16f, 0.18f, 0.24f, 0.92f);
    glm::vec4 border = hovered ? glm::vec4(0.95f, 0.95f, 1.0f, 1.0f) : glm::vec4(0.55f, 0.58f, 0.68f, 1.0f);
    glm::vec4 textColor = enabled ? glm::vec4(1.0f) : glm::vec4(0.45f, 0.45f, 0.48f, 1.0f);

    if (!enabled)
    {
        background = glm::vec4(0.10f, 0.10f, 0.14f, 0.80f);
        border = glm::vec4(0.28f, 0.28f, 0.34f, 1.0f);
    }

    renderer.drawRect(x - 4.0f, y - 4.0f, width + 8.0f, height + 8.0f, border);
    renderer.drawRect(x, y, width, height, background);

    float scale = 0.82f;
    float textY = y + height * 0.5f - renderer.getLineHeight(scale) * 0.5f;

    renderer.drawCenteredText(text, x + width * 0.5f, textY, scale, textColor);
}
