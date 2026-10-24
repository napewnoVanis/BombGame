#include "ArenaSeats.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cstdlib>
#include <string>

namespace {
    const glm::vec3 SEAT_SCALE = glm::vec3(3.0f, 5.0f, 5.0f);

    const glm::vec3 SPECTATOR_SCALE = glm::vec3(0.85f, 1.80f, 0.55f);

    void setSeatMaterial(Model& model, const std::string& materialName)
    {
        model.setMaterialDiffuseTexture(materialName, "assets/textures/seats/SeatBaseColor_4096px.png");

        model.setMaterialNormalTexture(materialName, "assets/textures/seats/SeatNormal_4096px.png");

        model.setMaterialRoughnessTexture(materialName, "assets/textures/seats/SeatMetallic_4096px-SeatRoughness_4096px@channels=G.png");

        model.setMaterialLightingSettings(materialName, 0.18f, 0.14f, 48.0f);
    }

    void setFrameMaterial(Model& model, const std::string& materialName)
    {
        model.setMaterialDiffuseTexture(materialName, "assets/textures/seats/FrameBaseColor_4096px.png");

        model.setMaterialNormalTexture(materialName, "assets/textures/seats/FrameNormal_4096px.png");

        model.setMaterialRoughnessTexture(materialName, "assets/textures/seats/FrameMetallic_4096px-FrameRoughness_4096px@channels=G.png");

        model.setMaterialLightingSettings(materialName, 0.15f, 0.30f, 64.0f);
    }
}

ArenaSeats::ArenaSeats()
{
}

void ArenaSeats::load()
{
    model.loadFromFile("assets/models/seats.obj");

    model.setDiffuseTexture("assets/textures/seats/SeatBaseColor_4096px.png");

    model.setNormalTexture("assets/textures/seats/SeatNormal_4096px.png");

    model.setRoughnessTexture("assets/textures/seats/SeatMetallic_4096px-SeatRoughness_4096px@channels=G.png");

    model.setLightingSettings(0.18f, 0.14f, 48.0f);

    setSeatMaterial(model, "Wood");
    setSeatMaterial(model, "Seat");
    setSeatMaterial(model, "Seats");
    setSeatMaterial(model, "seat");
    setSeatMaterial(model, "seats");

    setFrameMaterial(model, "Metal");
    setFrameMaterial(model, "Frame");
    setFrameMaterial(model, "frame");
    setFrameMaterial(model, "metal");

    redSpectatorModel.loadFromFile("assets/models/block.obj");
    redSpectatorModel.setColor(glm::vec4(0.90f, 0.08f, 0.06f, 1.0f));
    redSpectatorModel.setLightingSettings(0.35f, 0.04f, 16.0f);
    redSpectatorModel.setHeightSettings(0.0f, 1);
    redSpectatorModel.setUvRandomRotation(false);

    greenSpectatorModel.loadFromFile("assets/models/block.obj");
    greenSpectatorModel.setColor(glm::vec4(0.08f, 0.85f, 0.18f, 1.0f));
    greenSpectatorModel.setLightingSettings(0.35f, 0.04f, 16.0f);
    greenSpectatorModel.setHeightSettings(0.0f, 1);
    greenSpectatorModel.setUvRandomRotation(false);
}

void ArenaSeats::generate()
{
    instances.clear();

    redSpectatorInstances.clear();
    greenSpectatorInstances.clear();


    addSide(-31.0f, true, 0.0f);
    addSide(31.0f, true, 180.0f);

    addSide(-31.0f, false, 90.0f);
    addSide(31.0f, false, -90.0f);

    model.setInstances(instances);

    redSpectatorModel.setInstances(redSpectatorInstances);
    greenSpectatorModel.setInstances(greenSpectatorInstances);
}

glm::mat4 ArenaSeats::createSeatMatrix(glm::vec3 position, float rotationY) const
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, position);

    M = glm::rotate(M, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));


    M = glm::scale(M, SEAT_SCALE);

    return M;
}

glm::mat4 ArenaSeats::createSpectatorMatrix(glm::vec3 position, float rotationY) const
{
    glm::mat4 M = glm::mat4(1.0f);

    M = glm::translate(M, position);

    M = glm::rotate(M, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));

    M = glm::scale(M, SPECTATOR_SCALE);

    return M;
}

glm::vec3 ArenaSeats::localSeatPointToWorld(glm::vec3 sectionPosition, float rotationY, glm::vec3 localPosition) const
{
    glm::vec3 scaledLocalPosition = glm::vec3(localPosition.x * SEAT_SCALE.x, localPosition.y * SEAT_SCALE.y, localPosition.z * SEAT_SCALE.z);

    glm::mat4 R = glm::mat4(1.0f);

    R = glm::rotate(R, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));

    glm::vec3 rotatedPosition = glm::vec3(R * glm::vec4(scaledLocalPosition, 0.0f));

    return sectionPosition + rotatedPosition;
}

void ArenaSeats::addSide(float fixedCoordinate, bool alongX, float rotationY)
{


    const int count = 4;
    const float spacing = 12.65f;
    const float start = -((float)(count - 1) * spacing) * 0.5f;
    const float seatsY = 5.0f;

    for (int i = 0; i < count; i++)
    {
        float value = start + spacing * (float)i;

        glm::vec3 position;

        if (alongX)
        {
            position = glm::vec3(value, seatsY, fixedCoordinate);
        }
        else
        {
            position = glm::vec3(fixedCoordinate, seatsY, value);
        }

        instances.push_back(createSeatMatrix(position, rotationY));

        addSpectatorsForSection(position, rotationY);
    }
}

void ArenaSeats::addSpectatorsForSection(glm::vec3 sectionPosition, float rotationY)
{


    const int rows = 4;
    const int columns = 5;

    const int spawnChancePercent = 75;

    const float columnStart = -1.55f;
    const float columnSpacing = 0.78f;

    const float rowY[rows] = {
        0.55f,
        0.95f,
        1.35f,
        1.75f
    };

    const float rowZ[rows] = {
        0.58f,
        0.20f,
        -0.18f,
        -0.56f
    };

    for (int row = 0; row < rows; row++)
    {
        for (int column = 0; column < columns; column++)
        {
            if (!randomChance(spawnChancePercent))
            {
                continue;
            }

            float localX = columnStart + columnSpacing * (float)column;
            float localY = rowY[row];
            float localZ = rowZ[row];

            glm::vec3 localPosition = glm::vec3(localX, localY, localZ);

            glm::vec3 spectatorPosition = localSeatPointToWorld(sectionPosition, rotationY, localPosition);

            glm::mat4 spectatorMatrix = createSpectatorMatrix(spectatorPosition, rotationY);


            if (randomBool())
            {
                greenSpectatorInstances.push_back(spectatorMatrix);
            }
            else
            {
                redSpectatorInstances.push_back(spectatorMatrix);
            }
        }
    }
}

bool ArenaSeats::randomBool() const
{
    return rand() % 2 == 0;
}

bool ArenaSeats::randomChance(int percent) const
{
    if (percent <= 0)
    {
        return false;
    }

    if (percent >= 100)
    {
        return true;
    }

    return (rand() % 100) < percent;
}

void ArenaSeats::draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights)
{
    model.drawInstanced(shader, P, V, cameraPosition, lights);

    redSpectatorModel.drawInstanced(shader, P, V, cameraPosition, lights);

    greenSpectatorModel.drawInstanced(shader, P, V, cameraPosition, lights);
}
