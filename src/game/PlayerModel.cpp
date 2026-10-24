#include "PlayerModel.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <algorithm>

namespace {


    const float MODEL_FRONT_FIX_Y = 180.0f;


    const float CROUCH_MODEL_SCALE_Y = 0.62f;
}

PlayerModel::PlayerModel()
{
    animationState = PlayerAnimationState::Idle;
    animationTime = 0.0f;

    leftShoulderPivot = glm::vec3(-0.3125f, 1.625f, 0.0f);
    rightShoulderPivot = glm::vec3(0.3125f, 1.625f, 0.0f);

    leftHipPivot = glm::vec3(-0.208333f, 0.90625f, 0.0f);
    rightHipPivot = glm::vec3(0.197917f, 0.90625f, 0.0f);

    leftKneePivot = glm::vec3(-0.208333f, 0.46875f, 0.0f);
    rightKneePivot = glm::vec3(0.197917f, 0.46875f, 0.0f);
}

void PlayerModel::load(const std::string& teamTexturePath)
{
    loadParts();

    setupMaterials(bodyModel, teamTexturePath);
    setupMaterials(headModel, teamTexturePath);

    setupMaterials(leftSleeveModel, teamTexturePath);
    setupMaterials(leftArmModel, teamTexturePath);

    setupMaterials(rightSleeveModel, teamTexturePath);
    setupMaterials(rightArmModel, teamTexturePath);

    setupMaterials(leftUpperLegModel, teamTexturePath);
    setupMaterials(leftLowerLegModel, teamTexturePath);

    setupMaterials(rightUpperLegModel, teamTexturePath);
    setupMaterials(rightLowerLegModel, teamTexturePath);
}

void PlayerModel::loadParts()
{
    bodyModel.loadFilteredFromFile("assets/models/Player.obj", {"body"});

    headModel.loadFilteredFromFile("assets/models/Player.obj", {"head"});

    leftSleeveModel.loadFilteredFromFile("assets/models/Player.obj", {"start_left_arm"});

    leftArmModel.loadFilteredFromFile("assets/models/Player.obj", {"end_left_arm", "left_hand"});

    rightSleeveModel.loadFilteredFromFile("assets/models/Player.obj", {"start_right_arm"});

    rightArmModel.loadFilteredFromFile("assets/models/Player.obj", {"end_right_arm", "right_hand"});

    leftUpperLegModel.loadFilteredFromFile("assets/models/Player.obj", {"upper_left_leg"});

    leftLowerLegModel.loadFilteredFromFile("assets/models/Player.obj", {"bottom_left_leg", "left_feet"});

    rightUpperLegModel.loadFilteredFromFile("assets/models/Player.obj", {"upper_right_leg"});

    rightLowerLegModel.loadFilteredFromFile("assets/models/Player.obj", {"bottom_right_leg", "right_feet"});
}

void PlayerModel::setupMaterials(Model& model, const std::string& teamTexturePath)
{
    model.setColor(glm::vec4(1.0f));

    model.setLightingSettings(0.28f, 0.08f, 24.0f);

    model.setHeightSettings(0.0f, 1);

    model.setUvRandomRotation(false);

    model.setMaterialDiffuseTexture("m_8fb82bfa-f208-5789-ad34-ab083ba7a1e6", teamTexturePath);

    model.setMaterialDiffuseTexture("m_de6c603a-8e71-127f-60d1-80e3b8a0414c", teamTexturePath);

    model.setMaterialDiffuseTexture("m_c71e4c11-7872-de3a-54c0-b6457cc2719c", "assets/textures/player/main.png");

    model.setMaterialDiffuseTexture("m_5270608c-32d2-4a8f-2b10-63c26ba9253c", "assets/textures/player/head.png");

    model.setMaterialColor("none", glm::vec4(0.09f, 0.09f, 0.09f, 1.0f));

    model.setMaterialLightingSettings("m_8fb82bfa-f208-5789-ad34-ab083ba7a1e6", 0.28f, 0.08f, 24.0f);

    model.setMaterialLightingSettings("m_de6c603a-8e71-127f-60d1-80e3b8a0414c", 0.28f, 0.08f, 24.0f);

    model.setMaterialLightingSettings("m_c71e4c11-7872-de3a-54c0-b6457cc2719c", 0.28f, 0.08f, 24.0f);

    model.setMaterialLightingSettings("m_5270608c-32d2-4a8f-2b10-63c26ba9253c", 0.28f, 0.08f, 24.0f);

    model.setMaterialLightingSettings("none", 0.28f, 0.04f, 12.0f);
}

void PlayerModel::setAnimationState(PlayerAnimationState state)
{
    if (animationState == state)
    {
        return;
    }

    animationState = state;
    animationTime = 0.0f;
}

PlayerAnimationState PlayerModel::getAnimationState() const
{
    return animationState;
}

std::string PlayerModel::getAnimationStateName() const
{
    if (animationState == PlayerAnimationState::Idle)
    {
        return "Idle";
    }

    if (animationState == PlayerAnimationState::Run)
    {
        return "Run";
    }

    if (animationState == PlayerAnimationState::Jump)
    {
        return "Jump";
    }

    if (animationState == PlayerAnimationState::Crouch)
    {
        return "Crouch";
    }

    if (animationState == PlayerAnimationState::CrouchWalk)
    {
        return "CrouchWalk";
    }

    return "Unknown";
}

void PlayerModel::update(float deltaTime)
{
    animationTime += deltaTime;
}

PlayerAnimationPose PlayerModel::createPose() const
{
    if (animationState == PlayerAnimationState::Run)
    {
        return createRunPose();
    }

    if (animationState == PlayerAnimationState::Jump)
    {
        return createJumpPose();
    }

    if (animationState == PlayerAnimationState::Crouch)
    {
        return createCrouchPose();
    }

    if (animationState == PlayerAnimationState::CrouchWalk)
    {
        return createCrouchWalkPose();
    }

    return createIdlePose();
}

PlayerAnimationPose PlayerModel::createIdlePose() const
{
    PlayerAnimationPose pose;

    float wave = std::sin(animationTime * 2.0f);

    pose.modelScaleY = 1.0f;

    pose.bodyOffsetY = 0.0f;
    pose.bodyRotationX = 0.0f;
    pose.headRotationX = wave * 0.7f;

    pose.leftArmRotationX = 0.0f;
    pose.rightArmRotationX = 0.0f;

    pose.leftArmSideRotationZ = 85.0f;
    pose.rightArmSideRotationZ = -85.0f;

    pose.leftUpperLegRotationX = 0.0f;
    pose.rightUpperLegRotationX = 0.0f;

    pose.leftLowerLegRotationX = 0.0f;
    pose.rightLowerLegRotationX = 0.0f;

    return pose;
}

PlayerAnimationPose PlayerModel::createRunPose() const
{
    PlayerAnimationPose pose = createIdlePose();

    float cycle = std::sin(animationTime * 9.0f);
    float opposite = -cycle;

    pose.modelScaleY = 1.0f;

    pose.bodyOffsetY = std::abs(cycle) * 0.035f;
    pose.bodyRotationX = -5.0f;
    pose.headRotationX = 3.0f;

    pose.leftArmRotationX = opposite * 35.0f;
    pose.rightArmRotationX = cycle * 35.0f;

    pose.leftArmSideRotationZ = 78.0f;
    pose.rightArmSideRotationZ = -78.0f;

    pose.leftUpperLegRotationX = cycle * 42.0f;
    pose.rightUpperLegRotationX = opposite * 42.0f;

    pose.leftLowerLegRotationX = std::max(0.0f, -cycle) * 28.0f;
    pose.rightLowerLegRotationX = std::max(0.0f, cycle) * 28.0f;

    return pose;
}

PlayerAnimationPose PlayerModel::createJumpPose() const
{
    PlayerAnimationPose pose = createIdlePose();

    pose.modelScaleY = 1.0f;

    pose.bodyOffsetY = 0.08f;
    pose.bodyRotationX = -4.0f;
    pose.headRotationX = 4.0f;

    pose.leftArmRotationX = -18.0f;
    pose.rightArmRotationX = -18.0f;

    pose.leftArmSideRotationZ = 55.0f;
    pose.rightArmSideRotationZ = -55.0f;

    pose.leftUpperLegRotationX = -18.0f;
    pose.rightUpperLegRotationX = -14.0f;

    pose.leftLowerLegRotationX = 22.0f;
    pose.rightLowerLegRotationX = 18.0f;

    return pose;
}

PlayerAnimationPose PlayerModel::createCrouchPose() const
{
    PlayerAnimationPose pose = createIdlePose();


    pose.modelScaleY = CROUCH_MODEL_SCALE_Y;

    pose.bodyOffsetY = 0.0f;
    pose.bodyRotationX = 0.0f;
    pose.headRotationX = 0.0f;


    pose.leftArmRotationX = 0.0f;
    pose.rightArmRotationX = 0.0f;

    pose.leftArmSideRotationZ = 85.0f;
    pose.rightArmSideRotationZ = -85.0f;


    pose.leftUpperLegRotationX = 0.0f;
    pose.rightUpperLegRotationX = 0.0f;

    pose.leftLowerLegRotationX = 0.0f;
    pose.rightLowerLegRotationX = 0.0f;

    return pose;
}

PlayerAnimationPose PlayerModel::createCrouchWalkPose() const
{
    PlayerAnimationPose pose = createCrouchPose();

    float cycle = std::sin(animationTime * 4.5f);
    float opposite = -cycle;


    pose.leftUpperLegRotationX = cycle * 12.0f;
    pose.rightUpperLegRotationX = opposite * 12.0f;

    pose.leftLowerLegRotationX = std::max(0.0f, -cycle) * 8.0f;
    pose.rightLowerLegRotationX = std::max(0.0f, cycle) * 8.0f;


    pose.leftArmRotationX = 0.0f;
    pose.rightArmRotationX = 0.0f;

    pose.leftArmSideRotationZ = 85.0f;
    pose.rightArmSideRotationZ = -85.0f;

    return pose;
}

glm::mat4 PlayerModel::createBaseMatrix(glm::vec3 position, float rotationY, float scale, float modelScaleY) const
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, position);

    M = glm::rotate(M, glm::radians(rotationY + MODEL_FRONT_FIX_Y), glm::vec3(0.0f, 1.0f, 0.0f));


    M = glm::scale(M, glm::vec3(scale, scale * modelScaleY, scale));

    return M;
}

glm::mat4 PlayerModel::createUpperBodyMatrix(const glm::mat4& baseMatrix, const PlayerAnimationPose& pose) const
{
    glm::mat4 M = baseMatrix;

    M = glm::translate(M, glm::vec3(0.0f, pose.bodyOffsetY, 0.0f));

    return M;
}

glm::mat4 PlayerModel::createBodyMatrix(const glm::mat4& upperBodyMatrix, const PlayerAnimationPose& pose) const
{
    glm::mat4 M = upperBodyMatrix;

    M = glm::translate(M, glm::vec3(0.0f, 1.31f, 0.0f));

    M = glm::rotate(M, glm::radians(pose.bodyRotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::translate(M, glm::vec3(0.0f, -1.31f, 0.0f));

    return M;
}

glm::mat4 PlayerModel::createHeadMatrix(const glm::mat4& upperBodyMatrix, const PlayerAnimationPose& pose) const
{
    glm::mat4 M = upperBodyMatrix;

    M = glm::translate(M, glm::vec3(0.0f, 1.72f, 0.0f));

    M = glm::rotate(M, glm::radians(pose.headRotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::translate(M, glm::vec3(0.0f, -1.72f, 0.0f));

    return M;
}

glm::mat4 PlayerModel::createArmMatrix(const glm::mat4& upperBodyMatrix, glm::vec3 pivot, float rotationX, float rotationZ) const
{
    glm::mat4 M = upperBodyMatrix;

    M = glm::translate(M, pivot);

    M = glm::rotate(M, glm::radians(rotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::rotate(M, glm::radians(rotationZ), glm::vec3(0.0f, 0.0f, 1.0f));

    M = glm::translate(M, -pivot);

    return M;
}

glm::mat4 PlayerModel::createUpperLegMatrix(const glm::mat4& baseMatrix, glm::vec3 hipPivot, float rotationX) const
{
    glm::mat4 M = baseMatrix;

    M = glm::translate(M, hipPivot);

    M = glm::rotate(M, glm::radians(rotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::translate(M, -hipPivot);

    return M;
}

glm::mat4 PlayerModel::createLowerLegMatrix(const glm::mat4& baseMatrix, glm::vec3 hipPivot, glm::vec3 kneePivot, float upperRotationX, float lowerRotationX) const
{
    glm::mat4 M = baseMatrix;

    M = glm::translate(M, hipPivot);

    M = glm::rotate(M, glm::radians(upperRotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::translate(M, kneePivot - hipPivot);

    M = glm::rotate(M, glm::radians(lowerRotationX), glm::vec3(1.0f, 0.0f, 0.0f));

    M = glm::translate(M, -kneePivot);

    return M;
}

void PlayerModel::drawPart(Model& model, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::mat4& M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    model.draw(shader, P, V, M, cameraPosition, lights);
}

void PlayerModel::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::vec3 position, float rotationY, float scale, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    PlayerAnimationPose pose = createPose();

    glm::mat4 baseMatrix = createBaseMatrix(position, rotationY, scale, pose.modelScaleY);

    glm::mat4 upperBodyMatrix = createUpperBodyMatrix(baseMatrix, pose);

    drawPart(bodyModel, shader, P, V, createBodyMatrix(upperBodyMatrix, pose), cameraPosition, lights);

    drawPart(headModel, shader, P, V, createHeadMatrix(upperBodyMatrix, pose), cameraPosition, lights);

    glm::mat4 leftArmMatrix = createArmMatrix(upperBodyMatrix, leftShoulderPivot, pose.leftArmRotationX, pose.leftArmSideRotationZ);

    glm::mat4 rightArmMatrix = createArmMatrix(upperBodyMatrix, rightShoulderPivot, pose.rightArmRotationX, pose.rightArmSideRotationZ);


    drawPart(leftArmModel, shader, P, V, leftArmMatrix, cameraPosition, lights);

    drawPart(leftSleeveModel, shader, P, V, leftArmMatrix, cameraPosition, lights);

    drawPart(rightArmModel, shader, P, V, rightArmMatrix, cameraPosition, lights);

    drawPart(rightSleeveModel, shader, P, V, rightArmMatrix, cameraPosition, lights);

    drawPart(leftUpperLegModel, shader, P, V, createUpperLegMatrix(baseMatrix, leftHipPivot, pose.leftUpperLegRotationX), cameraPosition, lights);

    drawPart(leftLowerLegModel, shader, P, V, createLowerLegMatrix(baseMatrix, leftHipPivot, leftKneePivot, pose.leftUpperLegRotationX, pose.leftLowerLegRotationX), cameraPosition, lights);

    drawPart(rightUpperLegModel, shader, P, V, createUpperLegMatrix(baseMatrix, rightHipPivot, pose.rightUpperLegRotationX), cameraPosition, lights);

    drawPart(rightLowerLegModel, shader, P, V, createLowerLegMatrix(baseMatrix, rightHipPivot, rightKneePivot, pose.rightUpperLegRotationX, pose.rightLowerLegRotationX), cameraPosition, lights);
}
