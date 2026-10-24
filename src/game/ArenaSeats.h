#ifndef BOMBGAME_ARENASEATS_H
#define BOMBGAME_ARENASEATS_H

#include <glm/glm.hpp>
#include <vector>

#include "../graphics/Model.h"
#include "../graphics/MainShader.h"

class ArenaSeats {
public:
    ArenaSeats();

    void load();
    void generate();

    void draw(MainShader& shader, const glm::mat4& P, const glm::mat4& V, const glm::vec3& cameraPosition, const std::vector<PointLight>& lights);

private:
    Model model;

    Model redSpectatorModel;
    Model greenSpectatorModel;

    std::vector<glm::mat4> instances;

    std::vector<glm::mat4> redSpectatorInstances;
    std::vector<glm::mat4> greenSpectatorInstances;

    glm::mat4 createSeatMatrix(glm::vec3 position, float rotationY) const;
    glm::mat4 createSpectatorMatrix(glm::vec3 position, float rotationY) const;

    glm::vec3 localSeatPointToWorld(glm::vec3 sectionPosition, float rotationY, glm::vec3 localPosition) const;

    void addSide(float fixedCoordinate, bool alongX, float rotationY);

    void addSpectatorsForSection(glm::vec3 sectionPosition, float rotationY);

    bool randomBool() const;
    bool randomChance(int percent) const;
};

#endif
