#ifndef BOMBGAME_PLAYERMODEL_H
#define BOMBGAME_PLAYERMODEL_H

#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "../graphics/Model.h"
#include "../graphics/MainShader.h"

enum class PlayerAnimationState {
    Idle,
    Run,
    Jump,
    Crouch,
    CrouchWalk
};

struct PlayerAnimationPose {
    float modelScaleY;

    float bodyOffsetY;
    float bodyRotationX;
    float headRotationX;

    float leftArmRotationX;
    float rightArmRotationX;

    float leftArmSideRotationZ;
    float rightArmSideRotationZ;

    float leftUpperLegRotationX;
    float rightUpperLegRotationX;

    float leftLowerLegRotationX;
    float rightLowerLegRotationX;
};

class PlayerModel {
public:
    PlayerModel();

    void load(const std::string& teamTexturePath);

    void setAnimationState(PlayerAnimationState state);
    PlayerAnimationState getAnimationState() const;
    std::string getAnimationStateName() const;

    void update(float deltaTime);

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, glm::vec3 position, float rotationY, float scale, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    Model bodyModel;
    Model headModel;

    Model leftSleeveModel;
    Model leftArmModel;

    Model rightSleeveModel;
    Model rightArmModel;

    Model leftUpperLegModel;
    Model leftLowerLegModel;

    Model rightUpperLegModel;
    Model rightLowerLegModel;

    PlayerAnimationState animationState;
    float animationTime;

    glm::vec3 leftShoulderPivot;
    glm::vec3 rightShoulderPivot;

    glm::vec3 leftHipPivot;
    glm::vec3 rightHipPivot;

    glm::vec3 leftKneePivot;
    glm::vec3 rightKneePivot;

    void loadParts();
    void setupMaterials(Model& model, const std::string& teamTexturePath);

    PlayerAnimationPose createPose() const;

    PlayerAnimationPose createIdlePose() const;
    PlayerAnimationPose createRunPose() const;
    PlayerAnimationPose createJumpPose() const;
    PlayerAnimationPose createCrouchPose() const;
    PlayerAnimationPose createCrouchWalkPose() const;

    glm::mat4 createBaseMatrix(glm::vec3 position, float rotationY, float scale, float modelScaleY) const;

    glm::mat4 createUpperBodyMatrix(const glm::mat4& baseMatrix, const PlayerAnimationPose& pose) const;

    glm::mat4 createBodyMatrix(const glm::mat4& upperBodyMatrix, const PlayerAnimationPose& pose) const;

    glm::mat4 createHeadMatrix(const glm::mat4& upperBodyMatrix, const PlayerAnimationPose& pose) const;

    glm::mat4 createArmMatrix(const glm::mat4& upperBodyMatrix, glm::vec3 pivot, float rotationX, float rotationZ) const;

    glm::mat4 createUpperLegMatrix(const glm::mat4& baseMatrix, glm::vec3 hipPivot, float rotationX) const;

    glm::mat4 createLowerLegMatrix(const glm::mat4& baseMatrix, glm::vec3 hipPivot, glm::vec3 kneePivot, float upperRotationX, float lowerRotationX) const;

    void drawPart(Model& model, MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::mat4& M, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);
};

#endif
