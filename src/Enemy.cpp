#include "Enemy.h"
#include "Level.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kSize = 0.6f;
constexpr float kRadius = kSize * 0.5f;
constexpr float kSpeed = 2.0f;
constexpr float kSenseRange = 6.0f;
constexpr float kLoseRange = 9.0f;
constexpr float kWanderSpeed = 1.2f;
constexpr float kWanderRange = 12.0f;
constexpr float kWanderTime = 5.0f;
constexpr float kSearchTime = 4.0f;
constexpr float kSearchSpeed = 1.4f;
constexpr float kLookAroundSpeed = 2.0f;
constexpr float kArriveDistance = 0.5f;
constexpr DirectX::XMFLOAT3 kColor = { 0.02f, 0.02f, 0.03f };
constexpr DirectX::XMFLOAT3 kEyeColor = { 1.0f, 1.0f, 1.0f };
constexpr float kThickness = 0.04f;

}

Enemy::Enemy(float x, float z)
{
    m_x = x;
    m_z = z;
    m_facing = 0.0f;
    m_time = 0.0f;
    m_state = State::Wander;
    m_stateTime = 0.0f;
    m_targetX = x;
    m_targetZ = z;
    m_random.seed(static_cast<unsigned int>(x * 73.0f + z * 151.0f));
}

bool Enemy::IsTouching(float playerX, float playerZ, float playerRadius) const
{
    const float dx = playerX - m_x;
    const float dz = playerZ - m_z;
    const float reach = playerRadius + kRadius;
    const float distSq = dx * dx + dz * dz;
    return (distSq < reach * reach);
}

void Enemy::Update(float playerX, float playerZ, float dt)
{
    const float toPlayerX = playerX - m_x;
    const float toPlayerZ = playerZ - m_z;
    const float toPlayerLength = std::sqrt(toPlayerX * toPlayerX + toPlayerZ * toPlayerZ);

    switch (m_state) {
    case State::Wander: {
        const float dx = m_targetX - m_x;
        const float dz = m_targetZ - m_z;
        m_stateTime -= dt;
        if (m_stateTime <= 0.0f || dx * dx + dz * dz < kArriveDistance * kArriveDistance) {
            PickWanderTarget(playerX, playerZ);
        }
        MoveToward(m_targetX, m_targetZ, kWanderSpeed, dt);
        if (toPlayerLength < kSenseRange) {
            m_state = State::Chase;
        }
        break;
    }
    case State::Chase:
        m_targetX = playerX;
        m_targetZ = playerZ;
        MoveToward(playerX, playerZ, kSpeed, dt);
        if (toPlayerLength > kLoseRange) {
            m_state = State::Search;
            m_stateTime = kSearchTime;
        }
        break;
    case State::Search: {
        const float dx = m_targetX - m_x;
        const float dz = m_targetZ - m_z;
        if (dx * dx + dz * dz > kArriveDistance * kArriveDistance) {
            MoveToward(m_targetX, m_targetZ, kSearchSpeed, dt);
        } else {
            m_facing += dt * kLookAroundSpeed;
            m_stateTime -= dt;
        }
        if (toPlayerLength < kSenseRange) {
            m_state = State::Chase;
        } else if (m_stateTime <= 0.0f) {
            m_state = State::Wander;
            m_stateTime = 0.0f;
        }
        break;
    }
    }

    CollideWithLevel(m_x, m_z, kRadius);
    m_time += dt;
}

void Enemy::MoveToward(float targetX, float targetZ, float speed, float dt)
{
    float dx = targetX - m_x;
    float dz = targetZ - m_z;
    const float length = std::sqrt(dx * dx + dz * dz);
    if (length <= 0.0f) {
        return;
    }
    dx /= length;
    dz /= length;
    m_x += dx * speed * dt;
    m_z += dz * speed * dt;
    m_facing = std::atan2(dx, dz);
}

void Enemy::PickWanderTarget(float playerX, float playerZ)
{
    std::uniform_real_distribution<float> offset(-kWanderRange, kWanderRange);
    m_targetX = std::clamp(playerX + offset(m_random), 1.0f, static_cast<float>(LevelCols() - 2));
    m_targetZ = std::clamp(playerZ + offset(m_random), 1.0f, static_cast<float>(LevelRows() - 2));
    m_stateTime = kWanderTime;
}

void Enemy::Alert(float x, float z)
{
    if (m_state == State::Chase) {
        return;
    }
    m_state = State::Search;
    m_stateTime = kSearchTime;
    m_targetX = x;
    m_targetZ = z;
}

void Enemy::Draw(Graphics& graphics) const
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