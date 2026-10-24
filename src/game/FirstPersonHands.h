#ifndef BOMBGAME_FIRSTPERSONHANDS_H
#define BOMBGAME_FIRSTPERSONHANDS_H

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "../graphics/Model.h"
#include "../graphics/MainShader.h"

class FirstPersonHands {
public:
    FirstPersonHands();

    void load();
    void setTeamTexture(const std::string& texturePath);
    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    Model leftSleeveModel;
    Model leftEndArmModel;
    Model leftHandModel;

    Model rightSleeveModel;
    Model rightEndArmModel;
    Model rightHandModel;

    glm::vec3 leftArmPosition;
    glm::vec3 rightArmPosition;

    glm::vec3 leftArmRotation;
    glm::vec3 rightArmRotation;

    glm::vec3 leftArmCenter;
    glm::vec3 rightArmCenter;

    glm::vec3 armScale;
    std::string currentTeamTexture;

    void loadArmModels();
    void setupPlayerMaterials(Model& model);
    void applyTeamTexture(Model& model, const std::string& texturePath);
    glm::mat4 createArmMatrix(const glm::mat4& cameraWorld, glm::vec3 localPosition, glm::vec3 localRotation, glm::vec3 sourceCenter) const;
    void drawArm(Model& model, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const glm::mat4& M, const std::vector<PointLight>& lights);
};

#endif
