#include "Model.h"

#include "ObjLoader.h"
#include "TextureLoader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <utility>

Model::Model()
{
    defaultMaterial = createDefaultMaterial();
}

Model::~Model()
{
    deleteTextures();
}

ModelMaterial Model::createDefaultMaterial() const
{
    ModelMaterial material;

    material.diffuseTexture = 0;
    material.normalTexture = 0;
    material.heightTexture = 0;
    material.specularTexture = 0;
    material.aoTexture = 0;
    material.emissionTexture = 0;
    material.roughnessTexture = 0;

    material.settings.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    material.settings.useDiffuseMap = false;
    material.settings.useNormalMap = false;
    material.settings.useHeightMap = false;
    material.settings.useSpecularMap = false;
    material.settings.useAoMap = false;
    material.settings.useEmissionMap = false;
    material.settings.useRoughnessMap = false;
    material.settings.useUvRandomRotation = false;

    material.settings.heightScale = 0.02f;
    material.settings.heightSteps = 8;

    material.settings.ambientStrength = 0.12f;
    material.settings.specularStrength = 0.3f;
    material.settings.shininess = 32.0f;
    material.settings.emissionStrength = 1.0f;

    return material;
}
void Model::setUvRandomRotation(bool enabled)
{
    defaultMaterial.settings.useUvRandomRotation = enabled;
}
void Model::setMaterialUvRandomRotation(const std::string& materialName, bool enabled)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    material.settings.useUvRandomRotation = enabled;
}
void Model::loadFromFile(const std::string& path)
{
    meshes.clear();

    ModelData data = ObjLoader::load(path);

    for (const MeshData& meshData : data.meshes)
    {
        Mesh mesh;
        mesh.create(meshData);
        meshes.push_back(std::move(mesh));
    }
}


void Model::loadFilteredFromFile(const std::string& path, const std::vector<std::string>& nameKeywords)
{
    meshes.clear();

    ModelData data = ObjLoader::load(path);

    for (const MeshData& meshData : data.meshes)
    {
        bool accepted = false;

        for (const std::string& keyword : nameKeywords)
        {
            if (meshData.name.find(keyword) != std::string::npos)
            {
                accepted = true;
                break;
            }
        }

        if (!accepted)
        {
            continue;
        }

        Mesh mesh;
        mesh.create(meshData);
        meshes.push_back(std::move(mesh));
    }
}

void Model::createFromMeshData(const MeshData& data)
{
    meshes.clear();

    Mesh mesh;
    mesh.create(data);

    meshes.push_back(std::move(mesh));
}

void Model::setColor(glm::vec4 color)
{
    defaultMaterial.settings.color = color;
}

void Model::setDiffuseTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.diffuseTexture);
    defaultMaterial.diffuseTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useDiffuseMap = true;
}

void Model::setNormalTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.normalTexture);
    defaultMaterial.normalTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useNormalMap = true;
}

void Model::setHeightTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.heightTexture);
    defaultMaterial.heightTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useHeightMap = true;
}

void Model::setSpecularTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.specularTexture);
    defaultMaterial.specularTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useSpecularMap = true;
}

void Model::setAoTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.aoTexture);
    defaultMaterial.aoTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useAoMap = true;
}

void Model::setEmissionTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.emissionTexture);
    defaultMaterial.emissionTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useEmissionMap = true;
}

void Model::setRoughnessTexture(const std::string& path)
{
    deleteTexture(defaultMaterial.roughnessTexture);
    defaultMaterial.roughnessTexture = TextureLoader::loadTexture(path);
    defaultMaterial.settings.useRoughnessMap = true;
}

void Model::setHeightSettings(float scale, int steps)
{
    defaultMaterial.settings.heightScale = scale;
    defaultMaterial.settings.heightSteps = steps;
}

void Model::setLightingSettings(float ambientStrength, float specularStrength, float shininess)
{
    defaultMaterial.settings.ambientStrength = ambientStrength;
    defaultMaterial.settings.specularStrength = specularStrength;
    defaultMaterial.settings.shininess = shininess;
}

void Model::setEmissionStrength(float strength)
{
    defaultMaterial.settings.emissionStrength = strength;
}

void Model::setMaterialColor(const std::string& materialName, glm::vec4 color)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);
    material.settings.color = color;
}

void Model::setMaterialDiffuseTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.diffuseTexture);
    material.diffuseTexture = TextureLoader::loadTexture(path);
    material.settings.useDiffuseMap = true;
}

void Model::setMaterialNormalTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.normalTexture);
    material.normalTexture = TextureLoader::loadTexture(path);
    material.settings.useNormalMap = true;
}

void Model::setMaterialHeightTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.heightTexture);
    material.heightTexture = TextureLoader::loadTexture(path);
    material.settings.useHeightMap = true;
}

void Model::setMaterialSpecularTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.specularTexture);
    material.specularTexture = TextureLoader::loadTexture(path);
    material.settings.useSpecularMap = true;
}

void Model::setMaterialAoTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.aoTexture);
    material.aoTexture = TextureLoader::loadTexture(path);
    material.settings.useAoMap = true;
}

void Model::setMaterialEmissionTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.emissionTexture);
    material.emissionTexture = TextureLoader::loadTexture(path);
    material.settings.useEmissionMap = true;
}

void Model::setMaterialRoughnessTexture(const std::string& materialName, const std::string& path)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    deleteTexture(material.roughnessTexture);
    material.roughnessTexture = TextureLoader::loadTexture(path);
    material.settings.useRoughnessMap = true;
}

void Model::setMaterialHeightSettings(const std::string& materialName, float scale, int steps)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    material.settings.heightScale = scale;
    material.settings.heightSteps = steps;
}

void Model::setMaterialLightingSettings(const std::string& materialName, float ambientStrength, float specularStrength, float shininess)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    material.settings.ambientStrength = ambientStrength;
    material.settings.specularStrength = specularStrength;
    material.settings.shininess = shininess;
}

void Model::setMaterialEmissionStrength(const std::string& materialName, float strength)
{
    ModelMaterial& material = getOrCreateMaterial(materialName);

    material.settings.emissionStrength = strength;
}

void Model::setInstances(const std::vector<glm::mat4>& matrices)
{
    for (Mesh& mesh : meshes)
    {
        mesh.setInstances(matrices);
    }
}

void Model::clearInstances()
{
    for (Mesh& mesh : meshes)
    {
        mesh.clearInstances();
    }
}

void Model::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::mat4& M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights) const
{
    shader.use();

    shader.setUseInstancing(false);
    shader.setMatrices(P, V, M);
    shader.setCameraPosition(cameraPosition);
    shader.setLights(lights);

    for (const Mesh& mesh : meshes)
    {
        const ModelMaterial& material = getMaterialForMesh(mesh);

        shader.setMaterial(material.settings);
        bindMaterialTextures(material);

        mesh.draw();
    }
}

void Model::drawInstanced(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights) const
{
    shader.use();

    shader.setUseInstancing(true);
    shader.setMatrices(P, V, glm::mat4(1.0f));
    shader.setCameraPosition(cameraPosition);
    shader.setLights(lights);

    for (const Mesh& mesh : meshes)
    {
        const ModelMaterial& material = getMaterialForMesh(mesh);

        shader.setMaterial(material.settings);
        bindMaterialTextures(material);

        mesh.drawInstanced();
    }

    shader.setUseInstancing(false);
}

Mesh* Model::getMesh(const std::string& name)
{
    for (Mesh& mesh : meshes)
    {
        if (mesh.getName() == name)
        {
            return &mesh;
        }
    }

    return nullptr;
}

const std::vector<Mesh>& Model::getMeshes() const
{
    return meshes;
}

ModelMaterial& Model::getOrCreateMaterial(const std::string& materialName)
{
    if (materials.find(materialName) == materials.end())
    {
        materials[materialName] = createDefaultMaterial();
    }

    return materials[materialName];
}

const ModelMaterial& Model::getMaterialForMesh(const Mesh& mesh) const
{
    std::string materialName = mesh.getMaterial();

    auto iterator = materials.find(materialName);

    if (iterator != materials.end())
    {
        return iterator->second;
    }

    return defaultMaterial;
}

void Model::bindMaterialTextures(const ModelMaterial& material) const
{
    if (material.diffuseTexture != 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, material.diffuseTexture);
    }

    if (material.normalTexture != 0)
    {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, material.normalTexture);
    }

    if (material.heightTexture != 0)
    {
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, material.heightTexture);
    }

    if (material.specularTexture != 0)
    {
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, material.specularTexture);
    }

    if (material.aoTexture != 0)
    {
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, material.aoTexture);
    }

    if (material.emissionTexture != 0)
    {
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, material.emissionTexture);
    }

    if (material.roughnessTexture != 0)
    {
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D, material.roughnessTexture);
    }
}

void Model::deleteTextures()
{
    deleteMaterialTextures(defaultMaterial);

    for (auto& pair : materials)
    {
        deleteMaterialTextures(pair.second);
    }

    materials.clear();
}

void Model::deleteMaterialTextures(ModelMaterial& material)
{
    deleteTexture(material.diffuseTexture);
    deleteTexture(material.normalTexture);
    deleteTexture(material.heightTexture);
    deleteTexture(material.specularTexture);
    deleteTexture(material.aoTexture);
    deleteTexture(material.emissionTexture);
    deleteTexture(material.roughnessTexture);
}

void Model::deleteTexture(GLuint& texture)
{
    if (texture != 0)
    {
        glDeleteTextures(1, &texture);
        texture = 0;
    }
}
