#ifndef BOMBGAME_UIRENDERER_H
#define BOMBGAME_UIRENDERER_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <map>
#include <string>

struct UiGlyph {
    int id;
    int x;
    int y;
    int width;
    int height;
    int xOffset;
    int yOffset;
    int xAdvance;
};

class UiRenderer {
public:
    UiRenderer();
    ~UiRenderer();

    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;

    void load(const std::string& fontTexturePath, const std::string& fontDataPath);
    void begin(int windowWidth, int windowHeight);
    void end();

    void drawRect(float x, float y, float width, float height, glm::vec4 color);
    void drawText(const std::string& text, float x, float y, float scale, glm::vec4 color);
    void drawCenteredText(const std::string& text, float centerX, float y, float scale, glm::vec4 color);
    float measureTextWidth(const std::string& text, float scale) const;
    float getLineHeight(float scale) const;

private:
    GLuint program;
    GLuint vao;
    GLuint vbo;
    GLuint fontTexture;
    GLuint whiteTexture;

    int screenWidth;
    int screenHeight;
    int fontTextureWidth;
    int fontTextureHeight;
    int lineHeight;

    GLboolean previousDepthTest;
    GLboolean previousBlend;
    GLboolean previousDepthMask;
    GLint previousDepthFunc;

    std::map<int, UiGlyph> glyphs;

    std::string readFile(const std::string& path) const;
    GLuint compileShader(GLenum type, const std::string& source, const std::string& path) const;
    void linkProgram(GLuint vertexShader, GLuint fragmentShader);
    void createBuffers();
    void createWhiteTexture();
    void loadFontData(const std::string& path);
    void drawQuad(float x, float y, float width, float height, float u0, float v0, float u1, float v1, GLuint texture, glm::vec4 color, bool useTexture);
    void setProjection();
    GLint u(const char* name) const;
};

#endif
