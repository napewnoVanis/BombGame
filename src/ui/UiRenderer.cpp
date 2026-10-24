#include "UiRenderer.h"

#include "../graphics/TextureLoader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

struct UiVertex {
    glm::vec2 position;
    glm::vec2 uv;
};

UiRenderer::UiRenderer()
{
    program = 0;
    vao = 0;
    vbo = 0;
    fontTexture = 0;
    whiteTexture = 0;
    screenWidth = 1;
    screenHeight = 1;
    fontTextureWidth = 1;
    fontTextureHeight = 1;
    lineHeight = 32;
    previousDepthTest = GL_TRUE;
    previousBlend = GL_FALSE;
    previousDepthMask = GL_TRUE;
    previousDepthFunc = GL_LESS;
}

UiRenderer::~UiRenderer()
{
    if (vbo != 0)
    {
        glDeleteBuffers(1, &vbo);
    }

    if (vao != 0)
    {
        glDeleteVertexArrays(1, &vao);
    }

    if (fontTexture != 0)
    {
        glDeleteTextures(1, &fontTexture);
    }

    if (whiteTexture != 0)
    {
        glDeleteTextures(1, &whiteTexture);
    }

    if (program != 0)
    {
        glDeleteProgram(program);
    }
}

void UiRenderer::load(const std::string& fontTexturePath, const std::string& fontDataPath)
{
    std::string vertexSource = readFile("assets/shaders/ui.vert");
    std::string fragmentSource = readFile("assets/shaders/ui.frag");

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, "assets/shaders/ui.vert");
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, "assets/shaders/ui.frag");

    linkProgram(vertexShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    createBuffers();
    createWhiteTexture();

    fontTexture = TextureLoader::loadTexture(fontTexturePath, false);
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    loadFontData(fontDataPath);
}

void UiRenderer::begin(int windowWidth, int windowHeight)
{
    screenWidth = windowWidth;
    screenHeight = windowHeight;

    previousDepthTest = glIsEnabled(GL_DEPTH_TEST);
    previousBlend = glIsEnabled(GL_BLEND);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);

    glUseProgram(program);
    setProjection();
    glUniform1i(u("tex"), 0);

    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void UiRenderer::end()
{
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glActiveTexture(GL_TEXTURE0);

    glDepthMask(previousDepthMask);
    glDepthFunc(previousDepthFunc);

    if (previousBlend)
    {
        glEnable(GL_BLEND);
    }
    else
    {
        glDisable(GL_BLEND);
    }

    if (previousDepthTest)
    {
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }
}

void UiRenderer::drawRect(float x, float y, float width, float height, glm::vec4 color)
{
    drawQuad(x, y, width, height, 0.0f, 0.0f, 1.0f, 1.0f, whiteTexture, color, false);
}

void UiRenderer::drawText(const std::string& text, float x, float y, float scale, glm::vec4 color)
{
    float cursorX = x;

    for (char character : text)
    {
        int id = (unsigned char)character;
        auto iterator = glyphs.find(id);

        if (iterator == glyphs.end())
        {
            continue;
        }

        const UiGlyph& glyph = iterator->second;

        if (glyph.width > 0 && glyph.height > 0)
        {
            float drawX = cursorX + (float)glyph.xOffset * scale;
            float drawY = y + (float)glyph.yOffset * scale;
            float drawWidth = (float)glyph.width * scale;
            float drawHeight = (float)glyph.height * scale;

            float u0 = (float)glyph.x / (float)fontTextureWidth;
            float v0 = (float)glyph.y / (float)fontTextureHeight;
            float u1 = (float)(glyph.x + glyph.width) / (float)fontTextureWidth;
            float v1 = (float)(glyph.y + glyph.height) / (float)fontTextureHeight;

            drawQuad(drawX, drawY, drawWidth, drawHeight, u0, v0, u1, v1, fontTexture, color, true);
        }

        cursorX += (float)glyph.xAdvance * scale;
    }
}

void UiRenderer::drawCenteredText(const std::string& text, float centerX, float y, float scale, glm::vec4 color)
{
    float width = measureTextWidth(text, scale);
    drawText(text, centerX - width * 0.5f, y, scale, color);
}

float UiRenderer::measureTextWidth(const std::string& text, float scale) const
{
    float width = 0.0f;

    for (char character : text)
    {
        int id = (unsigned char)character;
        auto iterator = glyphs.find(id);

        if (iterator == glyphs.end())
        {
            continue;
        }

        width += (float)iterator->second.xAdvance * scale;
    }

    return width;
}

float UiRenderer::getLineHeight(float scale) const
{
    return (float)lineHeight * scale;
}

std::string UiRenderer::readFile(const std::string& path) const
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Error: failed to open UI shader file: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

GLuint UiRenderer::compileShader(GLenum type, const std::string& source, const std::string& path) const
{
    GLuint shader = glCreateShader(type);
    const char* sourcePointer = source.c_str();

    glShaderSource(shader, 1, &sourcePointer, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char infoLog[2048];
        glGetShaderInfoLog(shader, 2048, nullptr, infoLog);
        throw std::runtime_error("Error: failed to compile UI shader: " + path + "\n" + infoLog);
    }

    return shader;
}

void UiRenderer::linkProgram(GLuint vertexShader, GLuint fragmentShader)
{
    if (program != 0)
    {
        glDeleteProgram(program);
    }

    program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char infoLog[2048];
        glGetProgramInfoLog(program, 2048, nullptr, infoLog);
        throw std::runtime_error("Error: failed to link UI shader program\n" + std::string(infoLog));
    }
}

void UiRenderer::createBuffers()
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(UiVertex) * 6, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), (void*)sizeof(glm::vec2));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void UiRenderer::createWhiteTexture()
{
    unsigned char whitePixel[4] = {255, 255, 255, 255};

    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void UiRenderer::loadFontData(const std::string& path)
{
    glyphs.clear();

    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Error: failed to open font file: " + path);
    }

    std::string line;

    while (std::getline(file, line))
    {
        std::stringstream stream(line);
        std::string firstToken;
        stream >> firstToken;

        if (firstToken == "common")
        {
            std::string token;

            while (stream >> token)
            {
                size_t equalsPosition = token.find('=');

                if (equalsPosition == std::string::npos)
                {
                    continue;
                }

                std::string key = token.substr(0, equalsPosition);
                int value = std::stoi(token.substr(equalsPosition + 1));

                if (key == "lineHeight")
                {
                    lineHeight = value;
                }
                else if (key == "scaleW")
                {
                    fontTextureWidth = value;
                }
                else if (key == "scaleH")
                {
                    fontTextureHeight = value;
                }
            }
        }

        if (firstToken == "char")
        {
            UiGlyph glyph;
            glyph.id = 0;
            glyph.x = 0;
            glyph.y = 0;
            glyph.width = 0;
            glyph.height = 0;
            glyph.xOffset = 0;
            glyph.yOffset = 0;
            glyph.xAdvance = 0;

            std::string token;

            while (stream >> token)
            {
                size_t equalsPosition = token.find('=');

                if (equalsPosition == std::string::npos)
                {
                    continue;
                }

                std::string key = token.substr(0, equalsPosition);
                int value = std::stoi(token.substr(equalsPosition + 1));

                if (key == "id")
                {
                    glyph.id = value;
                }
                else if (key == "x")
                {
                    glyph.x = value;
                }
                else if (key == "y")
                {
                    glyph.y = value;
                }
                else if (key == "width")
                {
                    glyph.width = value;
                }
                else if (key == "height")
                {
                    glyph.height = value;
                }
                else if (key == "xoffset")
                {
                    glyph.xOffset = value;
                }
                else if (key == "yoffset")
                {
                    glyph.yOffset = value;
                }
                else if (key == "xadvance")
                {
                    glyph.xAdvance = value;
                }
            }

            glyphs[glyph.id] = glyph;
        }
    }
}

void UiRenderer::drawQuad(float x, float y, float width, float height, float u0, float v0, float u1, float v1, GLuint texture, glm::vec4 color, bool useTexture)
{
    UiVertex vertices[6];

    vertices[0] = {glm::vec2(x, y), glm::vec2(u0, v0)};
    vertices[1] = {glm::vec2(x + width, y), glm::vec2(u1, v0)};
    vertices[2] = {glm::vec2(x + width, y + height), glm::vec2(u1, v1)};
    vertices[3] = {glm::vec2(x, y), glm::vec2(u0, v0)};
    vertices[4] = {glm::vec2(x + width, y + height), glm::vec2(u1, v1)};
    vertices[5] = {glm::vec2(x, y + height), glm::vec2(u0, v1)};

    glUseProgram(program);
    glUniform4f(u("color"), color.r, color.g, color.b, color.a);
    glUniform1i(u("useTexture"), useTexture ? 1 : 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void UiRenderer::setProjection()
{
    glm::mat4 projection = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f);
    glUniformMatrix4fv(u("projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

GLint UiRenderer::u(const char* name) const
{
    return glGetUniformLocation(program, name);
}
