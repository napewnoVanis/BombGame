#include "TextBox.h"

#include "../core/Input.h"

#include <GLFW/glfw3.h>

TextBox::TextBox()
{
    x = 0.0f;
    y = 0.0f;
    width = 0.0f;
    height = 0.0f;
    text = "";
    placeholder = "";
    active = false;
    digitsOnly = false;
    maxLength = 32;
    cursorTimer = 0.0f;
    cursorVisible = true;
}

TextBox::TextBox(float x, float y, float width, float height)
{
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    text = "";
    placeholder = "";
    active = false;
    digitsOnly = false;
    maxLength = 32;
    cursorTimer = 0.0f;
    cursorVisible = true;
}

void TextBox::setBounds(float x, float y, float width, float height)
{
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
}

void TextBox::setPlaceholder(const std::string& placeholder)
{
    this->placeholder = placeholder;
}

void TextBox::setText(const std::string& text)
{
    this->text = "";

    for (char character : text)
    {
        if ((int)this->text.size() >= maxLength)
        {
            break;
        }

        if (isAllowedCharacter(character))
        {
            this->text.push_back(character);
        }
    }
}

void TextBox::setMaxLength(int maxLength)
{
    this->maxLength = maxLength;

    if ((int)text.size() > this->maxLength)
    {
        text.resize(this->maxLength);
    }
}

void TextBox::setDigitsOnly(bool digitsOnly)
{
    this->digitsOnly = digitsOnly;
    setText(text);
}

void TextBox::setActive(bool active)
{
    this->active = active;
    cursorTimer = 0.0f;
    cursorVisible = true;
}

void TextBox::update(float deltaTime)
{
    if (Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))
    {
        active = containsMouse();
        cursorTimer = 0.0f;
        cursorVisible = true;
    }

    if (!active)
    {
        return;
    }

    const std::string& typedCharacters = Input::getTypedCharacters();
    char lastAcceptedCharacter = 0;

    for (char character : typedCharacters)
    {
        if ((int)text.size() >= maxLength)
        {
            break;
        }

        if (character == lastAcceptedCharacter)
        {
            continue;
        }

        if (isAllowedCharacter(character))
        {
            text.push_back(character);
            lastAcceptedCharacter = character;
        }
    }

    if (Input::isKeyPressed(GLFW_KEY_BACKSPACE) && !text.empty())
    {
        text.pop_back();
    }

    if (Input::isKeyPressed(GLFW_KEY_ESCAPE) || Input::isKeyPressed(GLFW_KEY_ENTER))
    {
        active = false;
    }

    cursorTimer += deltaTime;

    if (cursorTimer >= 0.45f)
    {
        cursorTimer = 0.0f;
        cursorVisible = !cursorVisible;
    }
}

void TextBox::draw(UiRenderer& renderer) const
{
    glm::vec4 border = active ? glm::vec4(0.95f, 0.95f, 1.0f, 1.0f) : glm::vec4(0.55f, 0.58f, 0.68f, 1.0f);
    glm::vec4 background = active ? glm::vec4(0.14f, 0.16f, 0.23f, 0.95f) : glm::vec4(0.10f, 0.11f, 0.16f, 0.92f);
    float scale = 0.72f;
    float textY = y + height * 0.5f - renderer.getLineHeight(scale) * 0.5f;
    std::string visibleText = text.empty() ? placeholder : text;
    glm::vec4 textColor = text.empty() ? glm::vec4(0.52f, 0.55f, 0.62f, 1.0f) : glm::vec4(1.0f);

    renderer.drawRect(x - 4.0f, y - 4.0f, width + 8.0f, height + 8.0f, border);
    renderer.drawRect(x, y, width, height, background);
    renderer.drawText(visibleText, x + 18.0f, textY, scale, textColor);

    if (active && cursorVisible)
    {
        float cursorX = x + 18.0f + renderer.measureTextWidth(text, scale) + 4.0f;
        renderer.drawRect(cursorX, y + 15.0f, 3.0f, height - 30.0f, glm::vec4(1.0f));
    }
}

const std::string& TextBox::getText() const
{
    return text;
}

bool TextBox::getActive() const
{
    return active;
}

bool TextBox::containsMouse() const
{
    float mouseX = Input::getMouseX();
    float mouseY = Input::getMouseY();

    return mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height;
}

bool TextBox::isAllowedCharacter(char character) const
{
    if (digitsOnly)
    {
        return character >= '0' && character <= '9';
    }

    if (character >= 'a' && character <= 'z')
    {
        return true;
    }

    if (character >= 'A' && character <= 'Z')
    {
        return true;
    }

    if (character >= '0' && character <= '9')
    {
        return true;
    }

    return character == '.' || character == ':' || character == '-' || character == '_' || character == ' ';
}
