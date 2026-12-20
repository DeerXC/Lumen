#pragma once

#include "Graphics.h"

class Window;

class Player
{
public:
    static constexpr float kRadius = 0.3f;
    static constexpr DirectX::XMFLOAT3 kCandleColor = { 0.55f, 0.85f, 1.0f };

    void Reset(float x, float z);
    void Update(const Window& window, float dt);
    void AddCandle(float amount);

    float GetX() const { return m_x; }
    float GetZ() const { return m_z; }
    float GetLightRadius() const;
    PointLight GetCandleLight(float radius, float intensity) const;
    void Draw(Graphics& graphics, float time) const;

private:
    float GetBob() const;
    float GetWax() const;
    void DrawFlame(Graphics& graphics, DirectX::FXMMATRIX place, float time) const;

    float m_x = 0.0f;
    float m_z = 0.0f;
    float m_facing = 0.0f;
    float m_walkTime = 0.0f;
    float m_candle = 0.0f;
};
