#pragma once

#include "Graphics.h"

class Enemy
{
public:
    Enemy(float x, float z);

    void Update(float playerX, float playerZ, float dt);
    bool IsTouching(float playerX, float playerZ, float playerRadius);
    void Reset();
    void Draw(Graphics& graphics);

private:
    float m_x;
    float m_z;
    float m_startX;
    float m_startZ;
    float m_facing;
    float m_time;
};
