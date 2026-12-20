#pragma once

#include "Graphics.h"

#include <random>

class Enemy
{
public:
    Enemy(float x, float z);

    void Update(float playerX, float playerZ, float dt);
    bool IsTouching(float playerX, float playerZ, float playerRadius);
    void Draw(Graphics& graphics) const;
    void Alert(float x, float z);

private:
    enum class State
    {
        Wander,
        Chase,
        Search,
    };

    void MoveToward(float targetX, float targetZ, float speed, float dt);
    void PickWanderTarget(float playerX, float playerZ);

    float m_x;
    float m_z;
    float m_startX;
    float m_startZ;
    float m_facing;
    float m_time;
    State m_state;
    float m_stateTime;
    float m_targetX;
    float m_targetZ;
    std::mt19937 m_random;
};
