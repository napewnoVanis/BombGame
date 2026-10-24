#ifndef BOMBGAME_MESH_H
#define BOMBGAME_MESH_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "ObjLoader.h"

class Mesh {
public:
    Mesh();
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other);
    Mesh& operator=(Mesh&& other);

    void create(const MeshData& data);

    void setInstances(const std::vector<glm::mat4>& matrices);
    void clearInstances();

    void draw() const;
    void drawInstanced() const;

    std::string getName() const;
    std::string getMaterial() const;
    int getVertexCount() const;
    int getInstanceCount() const;

private:
    GLuint vao;
    GLuint vbo;
    GLuint instanceVbo;

    int vertexCount;
    int instanceCount;

    std::string name;
    std::string material;

    void free();
};

#endif
