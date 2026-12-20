#pragma once

#include "Graphics.h"

class Campfire
{
public:
    void Place(float x, float z);
    bool Contains(float x, float z) const;

    float GetX() const { return m_x; }
    float GetZ() const { return m_z; }
    PointLight GetLight(float time, float fade) const;
    void Draw(Graphics& graphics) const;

private:
    float m_x = 0.0f;
    float m_z = 0.0f;
};
