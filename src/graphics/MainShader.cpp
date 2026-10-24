#include "MainShader.h"
#include "MainShader.h"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

MainShader::MainShader()
{
    program = 0;
}

MainShader::~MainShader()
{
    if (program != 0)
    {
        glDeleteProgram(program);
    }
}

void MainShader::load()
{
    std::string vertexSource = readFile("assets/shaders/main.vert");
    std::string geometrySource = readFile("assets/shaders/main.geom");
    std::string fragmentSource = readFile("assets/shaders/main.frag");

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, "shaders/main.vert");
    GLuint geometryShader = compileShader(GL_GEOMETRY_SHADER, geometrySource, "shaders/main.geom");
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, "shaders/main.frag");

    linkProgram(vertexShader, geometryShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(geometryShader);
    glDeleteShader(fragmentShader);

    use();
    setTextureUnits();
    setDefaultMaterial();
    setUseInstancing(false);
}
void MainShader::setUseInstancing(bool value)
{
    glUniform1i(u("useInstancing"), value ? 1 : 0);
}
void MainShader::use()
{
    glUseProgram(program);
}

void MainShader::setMatrices(glm::mat4 P, glm::mat4 V, glm::mat4 M)
{
    glUniformMatrix4fv(u("P"), 1, GL_FALSE, glm::value_ptr(P));
    glUniformMatrix4fv(u("V"), 1, GL_FALSE, glm::value_ptr(V));
    glUniformMatrix4fv(u("M"), 1, GL_FALSE, glm::value_ptr(M));
}

void MainShader::setCameraPosition(glm::vec3 position)
{
    glUniform3f(u("cameraPosition"), position.x, position.y, position.z);
}

void MainShader::setMaterial(const MaterialSettings& material)
{
    glUniform4f(u("color"), material.color.r, material.color.g, material.color.b, material.color.a);

    glUniform1i(u("useDiffuseMap"), material.useDiffuseMap ? 1 : 0);
    glUniform1i(u("useNormalMap"), material.useNormalMap ? 1 : 0);
    glUniform1i(u("useHeightMap"), material.useHeightMap ? 1 : 0);
    glUniform1i(u("useSpecularMap"), material.useSpecularMap ? 1 : 0);
    glUniform1i(u("useAoMap"), material.useAoMap ? 1 : 0);
    glUniform1i(u("useEmissionMap"), material.useEmissionMap ? 1 : 0);
    glUniform1i(u("useRoughnessMap"), material.useRoughnessMap ? 1 : 0);
    glUniform1i(u("useUvRandomRotation"), material.useUvRandomRotation ? 1 : 0);

    glUniform1f(u("heightScale"), material.heightScale);
    glUniform1i(u("heightSteps"), material.heightSteps);

    glUniform1f(u("ambientStrength"), material.ambientStrength);
    glUniform1f(u("specularStrength"), material.specularStrength);
    glUniform1f(u("shininess"), material.shininess);
    glUniform1f(u("emissionStrength"), material.emissionStrength);
}

void MainShader::setLights(const std::vector<PointLight>& lights)
{
    int count = (int)lights.size();

    if (count > MAX_LIGHTS)
    {
        count = MAX_LIGHTS;
    }

    glUniform1i(u("lightCount"), count);

    for (int i = 0; i < count; i++)
    {
        std::string index = std::to_string(i);

        glUniform3f(u(("lightPosition[" + index + "]").c_str()), lights[i].position.x, lights[i].position.y, lights[i].position.z);

        glUniform3f(u(("lightColor[" + index + "]").c_str()), lights[i].color.r, lights[i].color.g, lights[i].color.b);

        glUniform1f(u(("lightPower[" + index + "]").c_str()), lights[i].power);
    }
}

void MainShader::setDefaultMaterial()
{
    MaterialSettings material;

    material.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    material.useDiffuseMap = false;
    material.useNormalMap = false;
    material.useHeightMap = false;
    material.useSpecularMap = false;
    material.useAoMap = false;
    material.useEmissionMap = false;
    material.useRoughnessMap = false;
    material.useUvRandomRotation = false;
    material.heightScale = 0.02f;
    material.heightSteps = 8;

    material.ambientStrength = 0.12f;
    material.specularStrength = 0.3f;
    material.shininess = 32.0f;
    material.emissionStrength = 1.0f;

    setMaterial(material);
}

GLint MainShader::u(const char* name)
{
    return glGetUniformLocation(program, name);
}

GLint MainShader::a(const char* name)
{
    return glGetAttribLocation(program, name);
}

GLuint MainShader::getProgram()
{
    return program;
}

std::string MainShader::readFile(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Error: failed to open shader file: " + path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

GLuint MainShader::compileShader(GLenum type, const std::string& source, const std::string& path)
{
    GLuint shader = glCreateShader(type);
    const char* sourcePointer = source.c_str();

    glShaderSource(shader, 1, &sourcePointer, NULL);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char infoLog[2048];
        glGetShaderInfoLog(shader, 2048, NULL, infoLog);
        throw std::runtime_error("Error: failed to compile shader: " + path + "\n" + infoLog);
    }

    return shader;
}

void MainShader::linkProgram(GLuint vertexShader, GLuint geometryShader, GLuint fragmentShader)
{
    if (program != 0)
    {
        glDeleteProgram(program);
    }

    program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, geometryShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char infoLog[2048];
        glGetProgramInfoLog(program, 2048, NULL, infoLog);
        throw std::runtime_error("Error: failed to link shader program\n" + std::string(infoLog));
    }
}

void MainShader::setTextureUnits()
{
    glUniform1i(u("tex"), 0);
    glUniform1i(u("normalMap"), 1);
    glUniform1i(u("heightMap"), 2);
    glUniform1i(u("specularMap"), 3);
    glUniform1i(u("aoMap"), 4);
    glUniform1i(u("emissionMap"), 5);
    glUniform1i(u("roughnessMap"), 6);
}
