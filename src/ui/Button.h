#ifndef BOMBGAME_BUTTON_H
#define BOMBGAME_BUTTON_H

#include "UiRenderer.h"

#include <glm/glm.hpp>

#include <string>

class Button {
public:
    Button();
    Button(float x, float y, float width, float height, const std::string& text);

    void setBounds(float x, float y, float width, float height);
    void setText(const std::string& text);
    void setEnabled(bool enabled);

    bool containsMouse() const;
    bool isClicked() const;
    bool getEnabled() const;

    float getX() const;
    float getY() const;
    float getWidth() const;
    float getHeight() const;
    const std::string& getText() const;

    void draw(UiRenderer& renderer) const;

private:
    float x;
    float y;
    float width;
    float height;
    std::string text;
    bool enabled;
};

#endif
