#ifndef BOMBGAME_TEXTBOX_H
#define BOMBGAME_TEXTBOX_H

#include "UiRenderer.h"

#include <glm/glm.hpp>

#include <string>

class TextBox {
public:
    TextBox();
    TextBox(float x, float y, float width, float height);

    void setBounds(float x, float y, float width, float height);
    void setPlaceholder(const std::string& placeholder);
    void setText(const std::string& text);
    void setMaxLength(int maxLength);
    void setDigitsOnly(bool digitsOnly);
    void setActive(bool active);

    void update(float deltaTime);
    void draw(UiRenderer& renderer) const;

    const std::string& getText() const;
    bool getActive() const;

private:
    float x;
    float y;
    float width;
    float height;
    std::string text;
    std::string placeholder;
    bool active;
    bool digitsOnly;
    int maxLength;
    float cursorTimer;
    bool cursorVisible;

    bool containsMouse() const;
    bool isAllowedCharacter(char character) const;
};

#endif
