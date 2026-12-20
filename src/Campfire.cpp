#include "Campfire.h"
#include "Scenery.h"

#include <cmath>

namespace {

constexpr float kRadius = 3.0f;
constexpr float kStoneRingRadius = 2.4f;
constexpr int kStoneCount = 9;
constexpr DirectX::XMFLOAT3 kFireColor = { 1.0f, 0.55f, 0.2f };
constexpr DirectX::XMFLOAT3 kLogColor = { 0.2f, 0.13f, 0.08f };

}

void Campfire::Place(float x, float z)
{
    m_x = x;
    m_z = z;
}

bool Campfire::Contains(float x, float z) const
{
    const float dx = x - m_x;
    const float dz = z - m_z;
    return dx * dx + dz * dz < kRadius * kRadius;
}

PointLight Campfire::GetLight(float time, float fade) const
{
    return { { m_x, 0.3f, m_z }, kRadius + 1.5f, kFireColor, (1.2f + std::sin(time * 9.0f) * 0.1f) * fade };
}

void Campfire::Draw(Graphics& graphics) const
{
    for (int i = 0; i < kStoneCount; ++i) {
        const float angle = i * 6.28f / kStoneCount;
        const float size = 0.35f + 0.1f * std::sin(i * 2.7f);
        graphics.DrawCube(DirectX::XMMatrixScaling(size, size * 0.7f, size * 0.8f) *
                              DirectX::XMMatrixRotationY(angle * 1.7f) *
                              DirectX::XMMatrixTranslation(m_x + std::cos(angle) * kStoneRingRadius,
                                                           -0.5f + size * 0.3f,
                                                           m_z + std::sin(angle) * kStoneRingRadius),
                          kRockColor);
    }
    for (float angle : { 0.4f, 2.0f }) {
        graphics.DrawCube(DirectX::XMMatrixScaling(0.9f, 0.14f, 0.14f) * DirectX::XMMatrixRotationY(angle) *
                              DirectX::XMMatrixTranslation(m_x, -0.42f, m_z),
                          kLogColor);
    }
    graphics.DrawSphere(DirectX::XMMatrixScaling(0.35f, 0.6f, 0.35f) * DirectX::XMMatrixTranslation(m_x, -0.2f, m_z),
                        kFireColor, 1.0f);
}
