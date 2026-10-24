#include "Mesh.h"

#include <cstddef>

Mesh::Mesh()
{
    vao = 0;
    vbo = 0;
    instanceVbo = 0;

    vertexCount = 0;
    instanceCount = 0;

    name = "";
    material = "none";
}

Mesh::~Mesh()
{
    free();
}

Mesh::Mesh(Mesh&& other)
{
    vao = other.vao;
    vbo = other.vbo;
    instanceVbo = other.instanceVbo;

    vertexCount = other.vertexCount;
    instanceCount = other.instanceCount;

    name = other.name;
    material = other.material;

    other.vao = 0;
    other.vbo = 0;
    other.instanceVbo = 0;

    other.vertexCount = 0;
    other.instanceCount = 0;
}

Mesh& Mesh::operator=(Mesh&& other)
{
    if (this != &other)
    {
        free();

        vao = other.vao;
        vbo = other.vbo;
        instanceVbo = other.instanceVbo;

        vertexCount = other.vertexCount;
        instanceCount = other.instanceCount;

        name = other.name;
        material = other.material;

        other.vao = 0;
        other.vbo = 0;
        other.instanceVbo = 0;

        other.vertexCount = 0;
        other.instanceCount = 0;
    }

    return *this;
}

void Mesh::create(const MeshData& data)
{
    free();

    name = data.name;
    material = data.material;
    vertexCount = (int)data.vertices.size();

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.vertices.size() * sizeof(Vertex), data.vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));

    glBindVertexArray(0);
}

void Mesh::setInstances(const std::vector<glm::mat4>& matrices)
{
    instanceCount = (int)matrices.size();

    glBindVertexArray(vao);

    if (instanceVbo == 0)
    {
        glGenBuffers(1, &instanceVbo);
    }

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);

    glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)0);
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)sizeof(glm::vec4));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(sizeof(glm::vec4) * 2));
    glVertexAttribDivisor(6, 1);

    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(sizeof(glm::vec4) * 3));
    glVertexAttribDivisor(7, 1);

    glBindVertexArray(0);
}

void Mesh::clearInstances()
{
    instanceCount = 0;

    if (vao != 0)
    {
        glBindVertexArray(vao);

        for (int attribute = 4; attribute <= 7; attribute++)
        {
            glDisableVertexAttribArray(attribute);
            glVertexAttribDivisor(attribute, 0);
        }

        glBindVertexArray(0);
    }

    if (instanceVbo != 0)
    {
        glDeleteBuffers(1, &instanceVbo);
        instanceVbo = 0;
    }
}

void Mesh::draw() const
{
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

void Mesh::drawInstanced() const
{
    if (instanceCount <= 0 || instanceVbo == 0)
    {
        return;
    }

    glBindVertexArray(vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount, instanceCount);
    glBindVertexArray(0);
}

std::string Mesh::getName() const
{
    return name;
}

std::string Mesh::getMaterial() const
{
    return material;
}

int Mesh::getVertexCount() const
{
    return vertexCount;
}

int Mesh::getInstanceCount() const
{
    return instanceCount;
}

void Mesh::free()
{
    if (instanceVbo != 0)
    {
        glDeleteBuffers(1, &instanceVbo);
        instanceVbo = 0;
    }

    if (vbo != 0)
    {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }

    if (vao != 0)
    {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }

    vertexCount = 0;
    instanceCount = 0;
}
