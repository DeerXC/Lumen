#include "Player.h"
#include "Level.h"
#include "Window.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kSpeed = 3.0f;
constexpr float kStartCandle = 30.0f;
constexpr float kMaxCandle = 60.0f;
constexpr float kMaxWax = 0.8f;
constexpr float kLargeLightCandle = 40.0f;
constexpr float kMediumLightCandle = 15.0f;
constexpr float kLargeLightRadius = 5.0f;
constexpr float kMediumLightRadius = 3.5f;
constexpr float kSmallLightRadius = 2.0f;
constexpr float kBobSpeed = 12.0f;
constexpr float kBobHeight = 0.05f;
constexpr float kHeadTop = 0.3f;
constexpr DirectX::XMFLOAT3 kBodyColor = { 0.12f, 0.11f, 0.15f };
constexpr DirectX::XMFLOAT3 kHeadColor = { 0.17f, 0.15f, 0.21f };
constexpr DirectX::XMFLOAT3 kWaxColor = { 0.85f, 0.82f, 0.75f };
constexpr DirectX::XMFLOAT3 kEyeColor = { 0.75f, 0.95f, 1.0f };

}

void Player::Reset(float x, float z)
{
    m_x = x;
    m_z = z;
    m_facing = 0.0f;
    m_walkTime = 0.0f;
    m_candle = kStartCandle;
}

void Player::Update(const Window& window, float dt)
{
    float moveX = 0.0f;
    float moveZ = 0.0f;
    if (window.IsKeyDown('W')) {
        moveZ += 1.0f;
    }
    if (window.IsKeyDown('S')) {
        moveZ -= 1.0f;
    }
    if (window.IsKeyDown('A')) {
        moveX -= 1.0f;
    }
    if (window.IsKeyDown('D')) {
        moveX += 1.0f;
    }

    const float length = std::sqrt(moveX * moveX + moveZ * moveZ);
    if (length > 0.0f) {
        moveX /= length;
        moveZ /= length;
        m_facing = std::atan2(moveX, moveZ);
        m_walkTime += dt;
    }

    m_x += moveX * kSpeed * dt;
    m_z += moveZ * kSpeed * dt;
    CollideWithLevel(m_x, m_z, kRadius);

    m_candle -= dt;
    m_candle = std::max(0.0f, m_candle);
}

void Player::AddCandle(float amount)
{
    m_candle = std::min(kMaxCandle, m_candle + amount);
}

float Player::GetLightRadius() const
{
    if (m_candle >= kLargeLightCandle) {
        return kLargeLightRadius;
    } else if (m_candle >= kMediumLightCandle) {
        return kMediumLightRadius;
    } else if (m_candle > 0.0f) {
        return kSmallLightRadius;
    }
    return 0.0f;
}

PointLight Player::GetCandleLight(float radius, float intensity) const
{
    return { { m_x, GetBob() + kHeadTop + GetWax(), m_z }, radius, kCandleColor, intensity };
}

float Player::GetBob() const
{
    return std::abs(std::sin(m_walkTime * kBobSpeed)) * kBobHeight;
}

float Player::GetWax() const
{
    return kMaxWax * m_candle / kMaxCandle;
}

void Player::Draw(Graphics& graphics) const
{
    const float wax = GetWax();
    const float flameSize = GetLightRadius() / kLargeLightRadius;
    const DirectX::XMMATRIX place = DirectX::XMMatrixRotationY(m_facing) *
                                    DirectX::XMMatrixTranslation(m_x, GetBob(), m_z);

    graphics.DrawCube(DirectX::XMMatrixScaling(0.36f, 0.3f, 0.3f) *
                          DirectX::XMMatrixTranslation(0.0f, -0.35f, 0.0f) * place,
                      kBodyColor);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.5f, 0.45f, 0.45f) *
                          DirectX::XMMatrixTranslation(0.0f, 0.02f, 0.0f) * place,
                      kHeadColor);
    for (float side : { -1.0f, 1.0f }) {
        graphics.DrawSphere(DirectX::XMMatrixScaling(0.09f, 0.12f, 0.03f) *
                                DirectX::XMMatrixTranslation(0.11f * side, 0.05f, 0.23f) * place,
                            kEyeColor, 1.0f);
    }
    graphics.DrawCube(DirectX::XMMatrixScaling(0.12f, wax, 0.12f) *
                          DirectX::XMMatrixTranslation(0.0f, 0.245f + wax * 0.5f, 0.0f) * place,
                      kWaxColor);
    graphics.DrawSphere(DirectX::XMMatrixScaling(0.1f * flameSize, 0.16f * flameSize, 0.1f * flameSize) *
                            DirectX::XMMatrixTranslation(0.0f, kHeadTop + wax, 0.0f) * place,
                        kCandleColor, 1.0f);
}
