#include "Enemy.h"
#include "Level.h"

#include <cmath>

namespace {

constexpr float kSize = 0.6f;
constexpr float kRadius = kSize * 0.5f;
constexpr float kSpeed = 2.0f;
constexpr float kSenseRange = 6.0f;
constexpr DirectX::XMFLOAT3 kColor = { 0.8f, 0.1f, 0.1f };

}

Enemy::Enemy(float x, float z)
{
    m_x = x;
    m_z = z;
    m_startX = x;
    m_startZ = z;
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
    }
    if (toPlayerLength < kSenseRange) {
        m_x += toPlayerX * kSpeed * dt;
        m_z += toPlayerZ * kSpeed * dt;
    }

    CollideWithLevel(m_x, m_z, kRadius);
}

void Enemy::Draw(Graphics& graphics)
{
    graphics.DrawCube(DirectX::XMMatrixScaling(kSize, kSize, kSize) *
        DirectX::XMMatrixTranslation(m_x, -0.5f + kSize * 0.5f, m_z),
        kColor, 0.0f);
}