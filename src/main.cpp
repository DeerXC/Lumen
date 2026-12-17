#include "Graphics.h"
#include "Timer.h"
#include "Window.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <vector>

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kClearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
constexpr DirectX::XMFLOAT3 kCandleColor = { 1.0f, 0.85f, 0.6f };
constexpr DirectX::XMFLOAT3 kOrbColor = { 1.0f, 0.75f, 0.3f };
constexpr DirectX::XMFLOAT3 kEnemyColor = { 0.8f, 0.1f, 0.1f };
constexpr float kPlayerSpeed = 3.0f;
constexpr float kEnemySpeed = 2.0f;
constexpr float kEnemyPerceive = 6.0f;
constexpr float kStartCandle = 30.0f;
constexpr float kCameraFollow = 5.0f;
constexpr float kPlayerSize = 0.6f;
constexpr float kPlayerRadius = kPlayerSize * 0.5f;

constexpr const char* kLevel[] = {
    "####################",
    "#....#....E...#....#",
    "#.o..#...o....#..o.#",
    "#.........##.......#",
    "#....#...##...#....#",
    "##.###........###.##",
    "#......#....#......#",
    "#..o...#.##.#...o..#",
    "#......#....#......#",
    "##.###........###.##",
    "#....#...##...#....#",
    "#.........##.......#",
    "#.o..#....P...#..o.#",
    "####################",
};

struct Orb
{
    float x;
    float z;
    float respawn = 0.0f;
};

int LevelRows()
{
    return static_cast<int>(std::size(kLevel));
}

int LevelCols()
{
    return static_cast<int>(std::strlen(kLevel[0]));
}

void FindStart(char tile, float& x, float& z)
{
    const int rows = LevelRows();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; kLevel[row][col] != '\0'; ++col) {
            if (kLevel[row][col] == tile) {
                x = static_cast<float>(col);
                z = static_cast<float>(rows - 1 - row);
                return;
            }
        }
    }
}

std::vector<Orb> FindOrbs()
{
    std::vector<Orb> orbs;
    const int rows = LevelRows();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; kLevel[row][col] != '\0'; ++col) {
            if (kLevel[row][col] == 'o') {
                orbs.push_back({ static_cast<float>(col), static_cast<float>(rows - 1 - row) });
            }
        }
    }
    return orbs;
}

void DrawOrbs(Graphics& graphics, const std::vector<Orb>& orbs, float pulse)
{
    for (const Orb& orb : orbs) {
        if (orb.respawn > 0.0f) {
            continue;
        }
        graphics.DrawSphere(DirectX::XMMatrixScaling(0.3f, 0.3f, 0.3f) *
                                DirectX::XMMatrixTranslation(orb.x, 0.0f, orb.z),
                            kOrbColor, pulse);
    }
}

constexpr float kFloorMargin = 8.0f;

void DrawFloor(Graphics& graphics)
{
    const float cols = static_cast<float>(LevelCols());
    const float rows = static_cast<float>(LevelRows());
    graphics.DrawCube(DirectX::XMMatrixScaling(cols + kFloorMargin * 2, 0.1f, rows + kFloorMargin * 2) *
                      DirectX::XMMatrixTranslation((cols - 1.0f) * 0.5f, -0.55f, (rows - 1.0f) * 0.5f));
}

void DrawLevel(Graphics& graphics)
{
    const int rows = LevelRows();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; kLevel[row][col] != '\0'; ++col) {
            if (kLevel[row][col] == '#') {
                const float x = static_cast<float>(col);
                const float z = static_cast<float>(rows - 1 - row);
                graphics.DrawCube(DirectX::XMMatrixTranslation(x, 0.0f, z));
            }
        }
    }
}

constexpr float kOrbRadius = 0.15f;
constexpr float kOrbCandle = 10.0f;
constexpr float kOrbRespawnTime = 8.0f;
constexpr float kOrbLightRadius = 1.5f;
constexpr float kPulseSpeed = 3.0f;

bool IsTouchingOrb(const Orb& orb, float playerX, float playerZ)
{
    const float dx = playerX - orb.x;
    const float dz = playerZ - orb.z;
    const float reach = kPlayerRadius + kOrbRadius;
    const float distSq = dx * dx + dz * dz;
    return (distSq < reach * reach);
}

void PushOutOfWall(float& playerX, float& playerZ, float wallX, float wallZ)
{
    const float closestX = std::clamp(playerX, wallX - 0.5f, wallX + 0.5f);
    const float closestZ = std::clamp(playerZ, wallZ - 0.5f, wallZ + 0.5f);

    const float dx = playerX - closestX;
    const float dz = playerZ - closestZ;
    const float distSq = dx * dx + dz * dz;

    if (distSq >= kPlayerRadius * kPlayerRadius || distSq == 0.0f) {
        return;
    }

    const float dist = std::sqrt(distSq);
    const float push = (kPlayerRadius - dist) / dist;
    playerX += dx * push;
    playerZ += dz * push;
}

void CollideWithLevel(float& playerX, float& playerZ)
{
    const int rows = LevelRows();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; kLevel[row][col] != '\0'; ++col) {
            if (kLevel[row][col] == '#') {
                PushOutOfWall(playerX, playerZ, static_cast<float>(col), static_cast<float>(rows - 1 - row));
            }
        }
    }
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    Window window;
    if (!window.Create(instance, kWidth, kHeight, L"Lumen")) {
        MessageBoxW(nullptr, L"Failed to create the window", L"Lumen", MB_ICONERROR);
        return 1;
    }

    Graphics graphics;
    if (!graphics.Initialize(window.GetHandle(), kWidth, kHeight)) {
        return 1;
    }
    window.Show(showCommand);

    Timer timer;
    float playerX = 1.0f;
    float playerZ = 1.0f;
    FindStart('P', playerX, playerZ);
    float cameraX = playerX;
    float cameraZ = playerZ;

    float enemyX = 1.0f;
    float enemyZ = 1.0f;
    FindStart('E', enemyX, enemyZ);

    std::vector<Orb> orbs = FindOrbs();
    float candle = kStartCandle;
    float totalTime = 0.0f;

    while (window.ProcessMessages()) {
        const float dt = std::min(timer.Tick(), 0.1f);
        totalTime += dt;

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
        }

        playerX += moveX * kPlayerSpeed * dt;
        playerZ += moveZ * kPlayerSpeed * dt;

        candle -= dt;
        candle = std::max(0.0f, candle);

        CollideWithLevel(playerX, playerZ);

        float toPlayerX = playerX - enemyX;
        float toPlayerZ = playerZ - enemyZ;
        const float toPlayerLength = std::sqrt(toPlayerX * toPlayerX + toPlayerZ * toPlayerZ);
        if (toPlayerLength > 0) {
            toPlayerX /= toPlayerLength;
            toPlayerZ /= toPlayerLength;
        }
        if (toPlayerLength < kEnemyPerceive) {
            enemyX += toPlayerX * kEnemySpeed * dt;
            enemyZ += toPlayerZ * kEnemySpeed * dt;
        }

        CollideWithLevel(enemyX, enemyZ);

        if (toPlayerLength < kPlayerRadius + kPlayerRadius) {
            FindStart('P', playerX, playerZ);
            FindStart('E', enemyX, enemyZ);
            orbs = FindOrbs();
            candle = kStartCandle;
        }

        const float t = kCameraFollow * dt;
        cameraX = cameraX + (playerX - cameraX) * t;
        cameraZ = cameraZ + (playerZ - cameraZ) * t;

        for (Orb& orb : orbs) {
            if (orb.respawn > 0.0f) {
                orb.respawn -= dt;
                continue;
            }
            if (IsTouchingOrb(orb, playerX, playerZ)) {
                orb.respawn = kOrbRespawnTime;
                candle += kOrbCandle;
            }
        }

        float lightRadius = 0.0f;
        if (candle >= 40.0f) {
            lightRadius = 5.0f;
        } else if (candle >= 15.0f) {
            lightRadius = 3.5f;
        } else if (candle > 0.0f) {
            lightRadius = 2.0f;
        }

        const float orbPulse = std::sin(totalTime * kPulseSpeed) * 0.5f + 0.5f;

        std::vector<PointLight> lights;
        lights.push_back({ { playerX, 0.5f, playerZ }, lightRadius, kCandleColor, 1.0f });
        for (const Orb& orb : orbs) {
            if (orb.respawn > 0.0f) {
                continue;
            }
            lights.push_back({ { orb.x, 0.0f, orb.z }, kOrbLightRadius, kOrbColor, orbPulse });
        }
        graphics.SetLights(lights);
        graphics.SetTime(totalTime);

        graphics.SetView(DirectX::XMMatrixLookAtLH(
            DirectX::XMVectorSet(cameraX, 3.5f, cameraZ -5.0f, 0.0f),
            DirectX::XMVectorSet(cameraX, 0.0f, cameraZ, 0.0f),
            DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)));

        graphics.BeginFrame(kClearColor);
        DrawLevel(graphics);
        DrawFloor(graphics);
        DrawOrbs(graphics, orbs, orbPulse);
        graphics.DrawCube(DirectX::XMMatrixScaling(kPlayerSize, kPlayerSize, kPlayerSize) *
                          DirectX::XMMatrixTranslation(playerX, -0.5f + kPlayerSize * 0.5f, playerZ));
        graphics.DrawCube(DirectX::XMMatrixScaling(kPlayerSize, kPlayerSize, kPlayerSize) *
                          DirectX::XMMatrixTranslation(enemyX, -0.5f + kPlayerSize * 0.5f, enemyZ),
                          kEnemyColor, 0.0f);
        if (!graphics.EndFrame()) {
            return 1;
        }
    }
    return window.GetExitCode();
}
