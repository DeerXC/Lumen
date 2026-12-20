#pragma once

#include "Graphics.h"

#include <random>
#include <vector>

class Orbs
{
public:
    void Spawn(std::mt19937& random, float playerX, float playerZ);
    int Collect(std::mt19937& random, float playerX, float playerZ, float playerRadius, float dt);
    void AddLights(std::vector<PointLight>& lights, float centerX, float centerZ, float intensity) const;
    void Draw(Graphics& graphics, float pulse) const;

private:
    struct Orb
    {
        float x;
        float z;
        float respawn = 0.0f;
    };

    void Move(Orb& orb, std::mt19937& random, float playerX, float playerZ);

    std::vector<Orb> m_orbs;
};
