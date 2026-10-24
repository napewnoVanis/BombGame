#include "FirstPersonHands.h"

#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>

#include <string>

FirstPersonHands::FirstPersonHands()
{
    leftArmPosition = glm::vec3(-0.46f, -0.47f, -0.82f);
    rightArmPosition = glm::vec3(0.46f, -0.47f, -0.82f);

    leftArmRotation = glm::vec3(-10.0f, -135.0f, -10.0f);
    rightArmRotation = glm::vec3(-10.0f, 135.0f, 10.0f);

    leftArmCenter = glm::vec3(-0.828125f, 1.625f, 0.0f);
    rightArmCenter = glm::vec3(0.828125f, 1.625f, 0.0f);

    armScale = glm::vec3(0.90f, 0.90f, 0.90f);
    currentTeamTexture = "";
}

void FirstPersonHands::load()
{
    loadArmModels();

    setupPlayerMaterials(leftSleeveModel);
    setupPlayerMaterials(leftEndArmModel);
    setupPlayerMaterials(leftHandModel);

    setupPlayerMaterials(rightSleeveModel);
    setupPlayerMaterials(rightEndArmModel);
    setupPlayerMaterials(rightHandModel);
    setTeamTexture("assets/textures/player/team.png");
}

void FirstPersonHands::loadArmModels()
{
    leftSleeveModel.loadFilteredFromFile("assets/models/Player.obj", {"start_left_arm"});
    leftEndArmModel.loadFilteredFromFile("assets/models/Player.obj", {"end_left_arm"});
    leftHandModel.loadFilteredFromFile("assets/models/Player.obj", {"left_hand"});

    rightSleeveModel.loadFilteredFromFile("assets/models/Player.obj", {"start_right_arm"});
    rightEndArmModel.loadFilteredFromFile("assets/models/Player.obj", {"end_right_arm"});
    rightHandModel.loadFilteredFromFile("assets/models/Player.obj", {"right_hand"});
}

void FirstPersonHands::setupPlayerMaterials(Model& model)
{
    model.setColor(glm::vec4(1.0f));

    model.setLightingSettings(1.0f, 0.02f, 8.0f);
    model.setHeightSettings(0.0f, 1);
    model.setUvRandomRotation(false);

    applyTeamTexture(model, "assets/textures/player/team.png");
    model.setMaterialDiffuseTexture("m_c71e4c11-7872-de3a-54c0-b6457cc2719c", "assets/textures/player/main.png");
    model.setMaterialDiffuseTexture("m_5270608c-32d2-4a8f-2b10-63c26ba9253c", "assets/textures/player/head.png");

    model.setMaterialLightingSettings("m_8fb82bfa-f208-5789-ad34-ab083ba7a1e6", 1.0f, 0.02f, 8.0f);
    model.setMaterialLightingSettings("m_de6c603a-8e71-127f-60d1-80e3b8a0414c", 1.0f, 0.02f, 8.0f);
    model.setMaterialLightingSettings("m_c71e4c11-7872-de3a-54c0-b6457cc2719c", 1.0f, 0.02f, 8.0f);
    model.setMaterialLightingSettings("m_5270608c-32d2-4a8f-2b10-63c26ba9253c", 1.0f, 0.02f, 8.0f);

    model.setMaterialColor("none", glm::vec4(0.75f, 0.75f, 0.75f, 1.0f));
    model.setMaterialLightingSettings("none", 1.0f, 0.02f, 8.0f);
}

void FirstPersonHands::setTeamTexture(const std::string& texturePath)
{
    if (currentTeamTexture == texturePath)
    {
        return;
    }

    currentTeamTexture = texturePath;

    applyTeamTexture(leftSleeveModel, texturePath);
    applyTeamTexture(leftEndArmModel, texturePath);
    applyTeamTexture(leftHandModel, texturePath);

    applyTeamTexture(rightSleeveModel, texturePath);
    applyTeamTexture(rightEndArmModel, texturePath);
    applyTeamTexture(rightHandModel, texturePath);
}

void FirstPersonHands::applyTeamTexture(Model& model, const std::string& texturePath)
{
    model.setMaterialDiffuseTexture("m_8fb82bfa-f208-5789-ad34-ab083ba7a1e6", texturePath);
    model.setMaterialDiffuseTexture("m_de6c603a-8e71-127f-60d1-80e3b8a0414c", texturePath);
}

glm::mat4 FirstPersonHands::createArmMatrix(const glm::mat4& cameraWorld, glm::vec3 localPosition, glm::vec3 localRotation, glm::vec3 sourceCenter) const
{
    glm::mat4 M = cameraWorld;

    M = glm::translate(M, localPosition);
    M = glm::rotate(M, glm::radians(localRotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    M = glm::rotate(M, glm::radians(localRotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::rotate(M, glm::radians(localRotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    M = glm::scale(M, armScale);
    M = glm::translate(M, -sourceCenter);

    return M;
}

void FirstPersonHands::drawArm(Model& model, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const glm::mat4& M, const std::vector<PointLight>& lights)
{
    model.draw(shader, P, V, M, cameraPosition, lights);
}

void FirstPersonHands::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    glm::mat4 cameraWorld = glm::inverse(V);

    glm::mat4 leftArmMatrix = createArmMatrix(cameraWorld, leftArmPosition, leftArmRotation, leftArmCenter);
    glm::mat4 rightArmMatrix = createArmMatrix(cameraWorld, rightArmPosition, rightArmRotation, rightArmCenter);

    std::vector<PointLight> emptyLights;

    GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean depthMaskWasEnabled = GL_TRUE;

    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMaskWasEnabled);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    drawArm(leftEndArmModel, shader, P, V, cameraPosition, leftArmMatrix, emptyLights);
    drawArm(rightEndArmModel, shader, P, V, cameraPosition, rightArmMatrix, emptyLights);

    drawArm(leftSleeveModel, shader, P, V, cameraPosition, leftArmMatrix, emptyLights);
    drawArm(rightSleeveModel, shader, P, V, cameraPosition, rightArmMatrix, emptyLights);

    drawArm(leftHandModel, shader, P, V, cameraPosition, leftArmMatrix, emptyLights);
    drawArm(rightHandModel, shader, P, V, cameraPosition, rightArmMatrix, emptyLights);

    glDepthMask(depthMaskWasEnabled);

    if (depthTestWasEnabled)
    {
        glEnable(GL_DEPTH_TEST);
    }
}
