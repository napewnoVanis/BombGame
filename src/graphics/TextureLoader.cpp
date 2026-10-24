#include "TextureLoader.h"

#include <lodepng.h>
#include <vector>
#include <stdexcept>
#include <algorithm>

GLuint TextureLoader::loadTexture(const std::string& path)
{
    return loadTexture(path, true);
}

GLuint TextureLoader::loadTexture(const std::string& path, bool flipY)
{
    std::vector<unsigned char> image;
    unsigned width;
    unsigned height;

    unsigned error = lodepng::decode(image, width, height, path);

    if (error != 0)
    {
        throw std::runtime_error("Error: failed to load PNG texture: " + path);
    }

    if (flipY)
    {
        flipImageY(image, width, height);
    }

    GLuint texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data());

    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

void TextureLoader::flipImageY(std::vector<unsigned char>& image, unsigned width, unsigned height)
{
    unsigned rowSize = width * 4;

    std::vector<unsigned char> tempRow(rowSize);

    for (unsigned y = 0; y < height / 2; y++)
    {
        unsigned top = y * rowSize;
        unsigned bottom = (height - 1 - y) * rowSize;

        std::copy(image.begin() + top, image.begin() + top + rowSize, tempRow.begin());
        std::copy(image.begin() + bottom, image.begin() + bottom + rowSize, image.begin() + top);
        std::copy(tempRow.begin(), tempRow.end(), image.begin() + bottom);
    }
}
