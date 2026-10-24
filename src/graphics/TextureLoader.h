#ifndef BOMBGAME_TEXTURELOADER_H
#define BOMBGAME_TEXTURELOADER_H

#include <GL/glew.h>
#include <string>
#include <vector>

class TextureLoader {
public:
    static GLuint loadTexture(const std::string& path);
    static GLuint loadTexture(const std::string& path, bool flipY);

private:
    static void flipImageY(std::vector<unsigned char>& image, unsigned width, unsigned height);
};

#endif
