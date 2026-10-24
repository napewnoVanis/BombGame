#ifndef BOMBGAME_MODEL_H
#define BOMBGAME_MODEL_H

#include <GL/glew.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>
#include <map>

#include "Mesh.h"
#include "MainShader.h"

struct ModelMaterial {
    MaterialSettings settings;

    GLuint diffuseTexture;
    GLuint normalTexture;
    GLuint heightTexture;
    GLuint specularTexture;
    GLuint aoTexture;
    GLuint emissionTexture;
    GLuint roughnessTexture;
};

class Model {
public:
    Model();
    ~Model();

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    void loadFromFile(const std::string& path);
    void loadFilteredFromFile(const std::string& path, const std::vector<std::string>& nameKeywords);
    void createFromMeshData(const MeshData& data);

    void setColor(glm::vec4 color);

    void setDiffuseTexture(const std::string& path);
    void setNormalTexture(const std::string& path);
    void setHeightTexture(const std::string& path);
    void setSpecularTexture(const std::string& path);
    void setAoTexture(const std::string& path);
    void setEmissionTexture(const std::string& path);
    void setRoughnessTexture(const std::string& path);

    void setHeightSettings(float scale, int steps);
    void setLightingSettings(float ambientStrength, float specularStrength, float shininess);
    void setEmissionStrength(float strength);

    void setMaterialColor(const std::string& materialName, glm::vec4 color);
    void setUvRandomRotation(bool enabled);
    void setMaterialUvRandomRotation(const std::string& materialName, bool enabled);
    void setMaterialDiffuseTexture(const std::string& materialName, const std::string& path);
    void setMaterialNormalTexture(const std::string& materialName, const std::string& path);
    void setMaterialHeightTexture(const std::string& materialName, const std::string& path);
    void setMaterialSpecularTexture(const std::string& materialName, const std::string& path);
    void setMaterialAoTexture(const std::string& materialName, const std::string& path);
    void setMaterialEmissionTexture(const std::string& materialName, const std::string& path);
    void setMaterialRoughnessTexture(const std::string& materialName, const std::string& path);

    void setMaterialHeightSettings(const std::string& materialName, float scale, int steps);
    void setMaterialLightingSettings(const std::string& materialName, float ambientStrength, float specularStrength, float shininess);
    void setMaterialEmissionStrength(const std::string& materialName, float strength);

    void setInstances(const std::vector<glm::mat4>& matrices);
    void clearInstances();

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::mat4& M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights) const;

    void drawInstanced(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights) const;

    Mesh* getMesh(const std::string& name);
    const std::vector<Mesh>& getMeshes() const;

private:
    std::vector<Mesh> meshes;

    ModelMaterial defaultMaterial;
    std::map<std::string, ModelMaterial> materials;

    ModelMaterial createDefaultMaterial() const;

    ModelMaterial& getOrCreateMaterial(const std::string& materialName);
    const ModelMaterial& getMaterialForMesh(const Mesh& mesh) const;

    void bindMaterialTextures(const ModelMaterial& material) const;

    void deleteTextures();
    void deleteMaterialTextures(ModelMaterial& material);
    void deleteTexture(GLuint& texture);
};

#endif
