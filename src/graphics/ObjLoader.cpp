#include "ObjLoader.h"

#include <tiny_obj_loader.h>
#include <stdexcept>
#include <cmath>
#include <map>

ModelData ObjLoader::load(const std::string& path)
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn;
    std::string err;

    std::string directory;
    size_t slash = path.find_last_of("/\\");

    if (slash != std::string::npos)
    {
        directory = path.substr(0, slash + 1);
    }

    bool success = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str(), directory.c_str(), true);

    if (!success)
    {
        throw std::runtime_error("Error: failed to load OBJ file: " + path + "\n" + err);
    }

    ModelData model;

    for (const tinyobj::shape_t& shape : shapes)
    {
        std::map<std::string, MeshData> meshesByMaterial;

        size_t indexOffset = 0;

        for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++)
        {
            int faceVertexCount = shape.mesh.num_face_vertices[f];

            if (faceVertexCount != 3)
            {
                indexOffset += faceVertexCount;
                continue;
            }

            std::string materialName = "default";

            if (f < shape.mesh.material_ids.size())
            {
                int materialId = shape.mesh.material_ids[f];

                if (materialId >= 0 && materialId < (int)materials.size())
                {
                    materialName = materials[materialId].name;

                    if (materialName.empty())
                    {
                        materialName = "default";
                    }
                }
            }

            if (meshesByMaterial.find(materialName) == meshesByMaterial.end())
            {
                MeshData mesh;
                mesh.name = shape.name + "_" + materialName;
                mesh.material = materialName;

                meshesByMaterial[materialName] = mesh;
            }

            tinyobj::index_t i0 = shape.mesh.indices[indexOffset + 0];
            tinyobj::index_t i1 = shape.mesh.indices[indexOffset + 1];
            tinyobj::index_t i2 = shape.mesh.indices[indexOffset + 2];

            glm::vec4 p0 = glm::vec4(attrib.vertices[3 * i0.vertex_index + 0], attrib.vertices[3 * i0.vertex_index + 1], attrib.vertices[3 * i0.vertex_index + 2], 1.0f);

            glm::vec4 p1 = glm::vec4(attrib.vertices[3 * i1.vertex_index + 0], attrib.vertices[3 * i1.vertex_index + 1], attrib.vertices[3 * i1.vertex_index + 2], 1.0f);

            glm::vec4 p2 = glm::vec4(attrib.vertices[3 * i2.vertex_index + 0], attrib.vertices[3 * i2.vertex_index + 1], attrib.vertices[3 * i2.vertex_index + 2], 1.0f);

            glm::vec2 uv0 = glm::vec2(0.0f, 0.0f);
            glm::vec2 uv1 = glm::vec2(0.0f, 0.0f);
            glm::vec2 uv2 = glm::vec2(0.0f, 0.0f);

            if (i0.texcoord_index >= 0)
            {
                uv0 = glm::vec2(attrib.texcoords[2 * i0.texcoord_index + 0], attrib.texcoords[2 * i0.texcoord_index + 1]);
            }

            if (i1.texcoord_index >= 0)
            {
                uv1 = glm::vec2(attrib.texcoords[2 * i1.texcoord_index + 0], attrib.texcoords[2 * i1.texcoord_index + 1]);
            }

            if (i2.texcoord_index >= 0)
            {
                uv2 = glm::vec2(attrib.texcoords[2 * i2.texcoord_index + 0], attrib.texcoords[2 * i2.texcoord_index + 1]);
            }

            glm::vec4 faceNormal = calculateNormal(glm::vec3(p0), glm::vec3(p1), glm::vec3(p2));

            glm::vec4 n0 = faceNormal;
            glm::vec4 n1 = faceNormal;
            glm::vec4 n2 = faceNormal;

            if (i0.normal_index >= 0)
            {
                n0 = glm::vec4(glm::normalize(glm::vec3(attrib.normals[3 * i0.normal_index + 0], attrib.normals[3 * i0.normal_index + 1], attrib.normals[3 * i0.normal_index + 2])), 0.0f);
            }

            if (i1.normal_index >= 0)
            {
                n1 = glm::vec4(glm::normalize(glm::vec3(attrib.normals[3 * i1.normal_index + 0], attrib.normals[3 * i1.normal_index + 1], attrib.normals[3 * i1.normal_index + 2])), 0.0f);
            }

            if (i2.normal_index >= 0)
            {
                n2 = glm::vec4(glm::normalize(glm::vec3(attrib.normals[3 * i2.normal_index + 0], attrib.normals[3 * i2.normal_index + 1], attrib.normals[3 * i2.normal_index + 2])), 0.0f);
            }

            glm::vec4 tangent = calculateTangent(glm::vec3(p0), glm::vec3(p1), glm::vec3(p2), uv0, uv1, uv2);

            Vertex v0;
            v0.position = p0;
            v0.normal = n0;
            v0.texCoord = uv0;
            v0.tangent = tangent;

            Vertex v1;
            v1.position = p1;
            v1.normal = n1;
            v1.texCoord = uv1;
            v1.tangent = tangent;

            Vertex v2;
            v2.position = p2;
            v2.normal = n2;
            v2.texCoord = uv2;
            v2.tangent = tangent;

            meshesByMaterial[materialName].vertices.push_back(v0);
            meshesByMaterial[materialName].vertices.push_back(v1);
            meshesByMaterial[materialName].vertices.push_back(v2);

            indexOffset += faceVertexCount;
        }

        for (const auto& pair : meshesByMaterial)
        {
            if (!pair.second.vertices.empty())
            {
                model.meshes.push_back(pair.second);
            }
        }
    }

    return model;
}

glm::vec4 ObjLoader::calculateNormal(glm::vec3 a, glm::vec3 b, glm::vec3 c)
{
    glm::vec3 edge1 = b - a;
    glm::vec3 edge2 = c - a;
    glm::vec3 normal = glm::cross(edge1, edge2);

    if (glm::length(normal) < 0.00001f)
    {
        return glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
    }

    return glm::vec4(glm::normalize(normal), 0.0f);
}

glm::vec4 ObjLoader::calculateTangent(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec2 uv0, glm::vec2 uv1, glm::vec2 uv2)
{
    glm::vec3 edge1 = p1 - p0;
    glm::vec3 edge2 = p2 - p0;

    glm::vec2 deltaUv1 = uv1 - uv0;
    glm::vec2 deltaUv2 = uv2 - uv0;

    float denominator = deltaUv1.x * deltaUv2.y - deltaUv2.x * deltaUv1.y;

    if (std::abs(denominator) < 0.00001f)
    {
        return glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    }

    float f = 1.0f / denominator;

    glm::vec3 tangent;

    tangent.x = f * (deltaUv2.y * edge1.x - deltaUv1.y * edge2.x);
    tangent.y = f * (deltaUv2.y * edge1.y - deltaUv1.y * edge2.y);
    tangent.z = f * (deltaUv2.y * edge1.z - deltaUv1.y * edge2.z);

    if (glm::length(tangent) < 0.00001f)
    {
        return glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    }

    return glm::vec4(glm::normalize(tangent), 1.0f);
}
