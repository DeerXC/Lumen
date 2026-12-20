#include "Orbs.h"
#include "Level.h"
#include "Scenery.h"

namespace {

constexpr float kRadius = 0.15f;
constexpr float kRespawnTime = 8.0f;
constexpr float kLightRadius = 1.5f;
constexpr float kNearest = 10.0f;
constexpr float kFarthest = 25.0f;
constexpr int kRandomCount = 8;
constexpr DirectX::XMFLOAT3 kColor = { 1.0f, 0.6f, 0.2f };

}

void Orbs::Spawn(std::mt19937& random, float playerX, float playerZ)
{
    m_orbs.clear();
    for (const TilePosition& position : FindTiles('o')) {
        m_orbs.push_back({ position.x, position.z });
    }
    for (int i = 0; i < kRandomCount; ++i) {
        Orb orb{ playerX, playerZ };
        Move(orb, random, playerX, playerZ);
        m_orbs.push_back(orb);
    }
}

int Orbs::Collect(std::mt19937& random, float playerX, float playerZ, float playerRadius, float dt)
{
    int collected = 0;
    for (Orb& orb : m_orbs) {
        if (orb.respawn > 0.0f) {
            orb.respawn -= dt;
            continue;
        }
        const float dx = playerX - orb.x;
        const float dz = playerZ - orb.z;
        const float reach = playerRadius + kRadius;
        if (dx * dx + dz * dz < reach * reach) {
            orb.respawn = kRespawnTime;
            Move(orb, random, playerX, playerZ);
            collected += 1;
        }
    }
    return collected;
}

void Orbs::AddLights(std::vector<PointLight>& lights, float centerX, float centerZ, float intensity) const
{
    for (const Orb& orb : m_orbs) {
        if (orb.respawn > 0.0f || !IsWithinDrawDistance(orb.x, orb.z, centerX, centerZ)) {
            continue;
        }
        lights.push_back({ { orb.x, 0.0f, orb.z }, kLightRadius, kColor, intensity });
    }
}

void Orbs::Draw(Graphics& graphics, float pulse) const
{
    for (const Orb& orb : m_orbs) {
        if (orb.respawn > 0.0f) {
            continue;
        }
        graphics.DrawSphere(DirectX::XMMatrixScaling(kRadius * 2.0f, kRadius * 2.0f, kRadius * 2.0f) *
                                DirectX::XMMatrixTranslation(orb.x, 0.0f, orb.z),
                            kColor, pulse);
    }
}

void Orbs::Move(Orb& orb, std::mt19937& random, float playerX, float playerZ)
{
    FindOpenSpot(random, playerX, playerZ, kNearest, kFarthest, orb.x, orb.z);
}
