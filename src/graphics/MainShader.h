#ifndef BOMBGAME_MAINSHADER_H
#define BOMBGAME_MAINSHADER_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct MaterialSettings {
    glm::vec4 color;

    bool useDiffuseMap;
    bool useNormalMap;
    bool useHeightMap;
    bool useSpecularMap;
    bool useAoMap;
    bool useEmissionMap;
    bool useRoughnessMap;
    bool useUvRandomRotation;

    float heightScale;
    int heightSteps;

    float ambientStrength;
    float specularStrength;
    float shininess;
    float emissionStrength;
};

struct PointLight {
    glm::vec3 position;
    glm::vec3 color;
    float power;
};

class MainShader {
public:
    static const int MAX_LIGHTS = 16;

    MainShader();
    ~MainShader();

    MainShader(const MainShader&) = delete;
    MainShader& operator=(const MainShader&) = delete;

    void load();
    void use();

    void setMatrices(glm::mat4 P, glm::mat4 V, glm::mat4 M);
    void setCameraPosition(glm::vec3 position);
    void setMaterial(const MaterialSettings& material);
    void setLights(const std::vector<PointLight>& lights);
    void setDefaultMaterial();

    void setUseInstancing(bool value);

    GLint u(const char* name);
    GLint a(const char* name);

    GLuint getProgram();

private:
    GLuint program;

    std::string readFile(const std::string& path);
    GLuint compileShader(GLenum type, const std::string& source, const std::string& path);
    void linkProgram(GLuint vertexShader, GLuint geometryShader, GLuint fragmentShader);
    void setTextureUnits();
};

#endif
