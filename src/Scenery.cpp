#include "Scenery.h"
#include "Level.h"

namespace {

constexpr float kFloorMargin = 8.0f;
constexpr DirectX::XMFLOAT3 kTrunkColor = { 0.25f, 0.18f, 0.12f };
constexpr DirectX::XMFLOAT3 kLeafColor = { 0.12f, 0.22f, 0.16f };

}

bool IsWithinDrawDistance(float x, float z, float centerX, float centerZ)
{
    const float dx = x - centerX;
    const float dz = z - centerZ;
    return dx * dx + dz * dz <= kDrawDistance * kDrawDistance;
}

void DrawLevel(Graphics& graphics, float centerX, float centerZ)
{
    const int rows = LevelRows();
    const int cols = LevelCols();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (!IsWall(LevelTile(row, col))) {
                continue;
            }
            const float x = static_cast<float>(col);
            const float z = static_cast<float>(rows - 1 - row);
            if (!IsWithinDrawDistance(x, z, centerX, centerZ)) {
                continue;
            }
            graphics.DrawCube(DirectX::XMMatrixTranslation(x, 0.0f, z));
        }
    }
}

void DrawProps(Graphics& graphics, float centerX, float centerZ)
{
    for (const Prop& prop : LevelProps()) {
        if (!IsWithinDrawDistance(prop.x, prop.z, centerX, centerZ)) {
            continue;
        }
        const float s = prop.scale;
        const DirectX::XMMATRIX place = DirectX::XMMatrixRotationZ(prop.tilt) *
                                        DirectX::XMMatrixRotationY(prop.rotation) *
                                        DirectX::XMMatrixTranslation(prop.x, -0.5f, prop.z);
        if (prop.type == PropType::Tree) {
            graphics.DrawCube(DirectX::XMMatrixScaling(0.3f * s, 1.4f * s, 0.3f * s) *
                                  DirectX::XMMatrixTranslation(0.0f, 0.7f * s, 0.0f) * place,
                              kTrunkColor);
            graphics.DrawCube(DirectX::XMMatrixScaling(1.1f * s, 0.8f * s, 1.1f * s) *
                                  DirectX::XMMatrixRotationY(0.6f) *
                                  DirectX::XMMatrixTranslation(0.0f, 1.6f * s, 0.0f) * place,
                              kLeafColor);
        } else {
            graphics.DrawCube(DirectX::XMMatrixScaling(1.0f * s, 0.6f * s, 0.8f * s) *
                                  DirectX::XMMatrixTranslation(0.0f, 0.25f * s, 0.0f) * place,
                              kRockColor);
        }
    }
}

void DrawFloor(Graphics& graphics)
{
    const float cols = static_cast<float>(LevelCols());
    const float rows = static_cast<float>(LevelRows());
    graphics.DrawCube(DirectX::XMMatrixScaling(cols + kFloorMargin * 2, 0.1f, rows + kFloorMargin * 2) *
                      DirectX::XMMatrixTranslation((cols - 1.0f) * 0.5f, -0.55f, (rows - 1.0f) * 0.5f));
}
