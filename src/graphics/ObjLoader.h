#ifndef BOMBGAME_OBJLOADER_H
#define BOMBGAME_OBJLOADER_H

#include <glm/glm.hpp>
#include <string>
#include <vector>

struct Vertex {
    glm::vec4 position;
    glm::vec4 normal;
    glm::vec2 texCoord;
    glm::vec4 tangent;
};

struct MeshData {
    std::string name;
    std::string material;
    std::vector<Vertex> vertices;
};

struct ModelData {
    std::vector<MeshData> meshes;
};

class ObjLoader {
public:
    static ModelData load(const std::string& path);

private:
    static glm::vec4 calculateNormal(glm::vec3 a, glm::vec3 b, glm::vec3 c);

    static glm::vec4 calculateTangent(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec2 uv0, glm::vec2 uv1, glm::vec2 uv2);
};

#endif
