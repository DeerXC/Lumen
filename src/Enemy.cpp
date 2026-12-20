#include "Enemy.h"
#include "Level.h"

#include <cmath>

namespace {

constexpr float kSize = 0.6f;
constexpr float kRadius = kSize * 0.5f;
constexpr float kSpeed = 2.0f;
constexpr float kSenseRange = 6.0f;
constexpr DirectX::XMFLOAT3 kColor = { 0.02f, 0.02f, 0.03f };
constexpr DirectX::XMFLOAT3 kEyeColor = { 1.0f, 1.0f, 1.0f };
constexpr float kThickness = 0.04f;

}

Enemy::Enemy(float x, float z)
{
    m_x = x;
    m_z = z;
    m_startX = x;
    m_startZ = z;
    m_facing = 0.0f;
    m_time = 0.0f;
}

void Enemy::Reset()
{
    m_x = m_startX;
    m_z = m_startZ;
}

bool Enemy::IsTouching(float playerX, float playerZ, float playerRadius)
{
    const float dx = playerX - m_x;
    const float dz = playerZ - m_z;
    const float reach = playerRadius + kRadius;
    const float distSq = dx * dx + dz * dz;
    return (distSq < reach * reach);
}

void Enemy::Update(float playerX, float playerZ, float dt)
{
    float toPlayerX = playerX - m_x;
    float toPlayerZ = playerZ - m_z;
    const float toPlayerLength = std::sqrt(toPlayerX * toPlayerX + toPlayerZ * toPlayerZ);
    if (toPlayerLength > 0) {
        toPlayerX /= toPlayerLength;
        toPlayerZ /= toPlayerLength;
        m_facing = std::atan2(toPlayerX, toPlayerZ);
    }
    if (toPlayerLength < kSenseRange) {
        m_x += toPlayerX * kSpeed * dt;
        m_z += toPlayerZ * kSpeed * dt;
    }

    CollideWithLevel(m_x, m_z, kRadius);
    m_time += dt;
}

void Enemy::Draw(Graphics& graphics)
{
    const DirectX::XMMATRIX place = DirectX::XMMatrixRotationZ(std::sin(m_time * 3.0f) * 0.06f) *
                                    DirectX::XMMatrixRotationY(m_facing) *
                                    DirectX::XMMatrixTranslation(m_x, -0.5f, m_z);

    graphics.DrawCube(DirectX::XMMatrixScaling(0.55f, 0.12f, kThickness) *
                          DirectX::XMMatrixTranslation(0.0f, 0.06f, 0.0f) * place,
                      kColor, 0.0f);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.44f, 0.4f, kThickness) *
                          DirectX::XMMatrixTranslation(0.0f, 0.3f, 0.0f) * place,
                      kColor, 0.0f);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.34f, 0.4f, kThickness) * DirectX::XMMatrixRotationZ(0.08f) *
                          DirectX::XMMatrixTranslation(0.02f, 0.66f, 0.0f) * place,
                      kColor, 0.0f);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.3f, 0.3f, kThickness) * DirectX::XMMatrixRotationZ(-0.18f) *
                          DirectX::XMMatrixTranslation(0.06f, 1.0f, 0.0f) * place,
                      kColor, 0.0f);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.07f, 0.7f, kThickness) * DirectX::XMMatrixRotationZ(-0.3f) *
                          DirectX::XMMatrixTranslation(-0.3f, 0.5f, 0.0f) * place,
                      kColor, 0.0f);
    graphics.DrawCube(DirectX::XMMatrixScaling(0.07f, 0.8f, kThickness) * DirectX::XMMatrixRotationZ(0.22f) *
                          DirectX::XMMatrixTranslation(0.3f, 0.45f, 0.0f) * place,
                      kColor, 0.0f);
    for (float side : { -1.0f, 1.0f }) {
        graphics.DrawSphere(DirectX::XMMatrixScaling(0.06f, 0.04f, 0.02f) *
                                DirectX::XMMatrixTranslation(0.06f + 0.07f * side, 1.02f, kThickness * 0.5f) * place,
                            kEyeColor, 1.0f);
    }
}