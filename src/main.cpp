#include "Enemy.h"
#include "Graphics.h"
#include "Level.h"
#include "Font.h"
#include "Timer.h"
#include "Window.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kMaxDeltaTime = 0.1f;
constexpr float kClearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
constexpr DirectX::XMFLOAT4 kTextColor = { 1.0f, 0.85f, 0.6f, 1.0f };
constexpr DirectX::XMFLOAT4 kHintColor = { 0.6f, 0.6f, 0.6f, 1.0f };

constexpr float kPlayerSpeed = 3.0f;
constexpr float kPlayerSize = 0.6f;
constexpr float kPlayerRadius = kPlayerSize * 0.5f;
constexpr DirectX::XMFLOAT3 kBodyColor = { 0.12f, 0.11f, 0.15f };
constexpr DirectX::XMFLOAT3 kHeadColor = { 0.17f, 0.15f, 0.21f };
constexpr DirectX::XMFLOAT3 kWaxColor = { 0.85f, 0.82f, 0.75f };
constexpr DirectX::XMFLOAT3 kEyeColor = { 0.75f, 0.95f, 1.0f };

constexpr float kStartCandle = 30.0f;
constexpr float kMaxCandle = 60.0f;
constexpr float kMaxWax = 0.8f;
constexpr float kLargeLightCandle = 40.0f;
constexpr float kMediumLightCandle = 15.0f;
constexpr float kLargeLightRadius = 5.0f;
constexpr float kMediumLightRadius = 3.5f;
constexpr float kSmallLightRadius = 2.0f;
constexpr DirectX::XMFLOAT3 kCandleColor = { 0.55f, 0.85f, 1.0f };

constexpr float kCameraFollow = 5.0f;
constexpr float kCameraHeight = 4.7f;
constexpr float kCameraBack = 3.9f;
constexpr float kTitleLightRadius = 3.5f;
constexpr float kFadeTime = 2.0f;
constexpr float kDrawDistance = 16.0f;
constexpr float kFloorMargin = 8.0f;

constexpr float kLightningInterval = 15.0f;
constexpr float kFlashFadeSpeed = 1.5f;

constexpr float kOrbRadius = 0.15f;
constexpr float kOrbCandle = 10.0f;
constexpr int kOrbScore = 10;
constexpr float kOrbRespawnTime = 8.0f;
constexpr float kOrbLightRadius = 1.5f;
constexpr float kPulseSpeed = 3.0f;
constexpr float kOrbNearest = 10.0f;
constexpr float kOrbFarthest = 25.0f;
constexpr int kRandomOrbCount = 8;
constexpr DirectX::XMFLOAT3 kOrbColor = { 1.0f, 0.6f, 0.2f };

constexpr int kStartEnemyCount = 8;
constexpr float kStartEnemyNearest = 18.0f;
constexpr float kStartEnemyFarthest = 40.0f;
constexpr float kShadowNearest = 12.0f;
constexpr float kShadowFarthest = 16.0f;
constexpr size_t kMaxEnemies = 14;

constexpr float kCampfireRadius = 3.0f;
constexpr float kRefuelSpeed = 5.0f;
constexpr DirectX::XMFLOAT3 kCampfireColor = { 1.0f, 0.55f, 0.2f };
constexpr DirectX::XMFLOAT3 kLogColor = { 0.2f, 0.13f, 0.08f };

constexpr DirectX::XMFLOAT3 kTrunkColor = { 0.25f, 0.18f, 0.12f };
constexpr DirectX::XMFLOAT3 kLeafColor = { 0.12f, 0.22f, 0.16f };
constexpr DirectX::XMFLOAT3 kRockColor = { 0.35f, 0.35f, 0.38f };

enum class Scene
{
    Title,
    Playing,
    Result,
};

struct Orb
{
    float x;
    float z;
    float respawn = 0.0f;
};

std::vector<Orb> FindOrbs()
{
    std::vector<Orb> orbs;
    for (const TilePosition& position : FindTiles('o')) {
        orbs.push_back({ position.x, position.z });
    }
    return orbs;
}

std::vector<Enemy> FindEnemies()
{
    std::vector<Enemy> enemies;
    for (const TilePosition& position : FindTiles('E')) {
        enemies.emplace_back(position.x, position.z);
    }
    return enemies;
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

void DrawFloor(Graphics& graphics)
{
    const float cols = static_cast<float>(LevelCols());
    const float rows = static_cast<float>(LevelRows());
    graphics.DrawCube(DirectX::XMMatrixScaling(cols + kFloorMargin * 2, 0.1f, rows + kFloorMargin * 2) *
                      DirectX::XMMatrixTranslation((cols - 1.0f) * 0.5f, -0.55f, (rows - 1.0f) * 0.5f));
}

std::wstring ExecutableDirectory()
{
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring directory = path;
    return directory.substr(0, directory.find_last_of(L'\\') + 1);
}

void DrawCenteredText(Graphics& graphics, const Font& font, const std::string& text, float y, float scale,
                      const DirectX::XMFLOAT4& color)
{
    const float x = (graphics.GetWidth() - font.Measure(text, scale)) * 0.5f;
    font.Draw(graphics, text, x, y, scale, color);
}

void DrawProps(Graphics& graphics, float centerX, float centerZ)
{
    for (const Prop& prop : LevelProps()) {
        const float dx = prop.x - centerX;
        const float dz = prop.z - centerZ;
        if (dx * dx + dz * dz > kDrawDistance * kDrawDistance) {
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

void DrawPlayer(Graphics& graphics, float x, float z, float facing, float bob, float wax, float flameSize)
{
    const DirectX::XMMATRIX place = DirectX::XMMatrixRotationY(facing) * DirectX::XMMatrixTranslation(x, bob, z);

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
                            DirectX::XMMatrixTranslation(0.0f, 0.3f + wax, 0.0f) * place,
                        kCandleColor, 1.0f);
}

void DrawCampfire(Graphics& graphics, float x, float z)
{
    for (int i = 0; i < 9; ++i) {
        const float angle = i * 6.28f / 9.0f;
        const float size = 0.35f + 0.1f * std::sin(i * 2.7f);
        graphics.DrawCube(DirectX::XMMatrixScaling(size, size * 0.7f, size * 0.8f) *
                              DirectX::XMMatrixRotationY(angle * 1.7f) *
                              DirectX::XMMatrixTranslation(x + std::cos(angle) * 2.4f, -0.5f + size * 0.3f,
                                                           z + std::sin(angle) * 2.4f),
                          kRockColor);
    }
    for (float angle : { 0.4f, 2.0f }) {
        graphics.DrawCube(DirectX::XMMatrixScaling(0.9f, 0.14f, 0.14f) * DirectX::XMMatrixRotationY(angle) *
                              DirectX::XMMatrixTranslation(x, -0.42f, z),
                          kLogColor);
    }
    graphics.DrawSphere(DirectX::XMMatrixScaling(0.35f, 0.6f, 0.35f) *
                            DirectX::XMMatrixTranslation(x, -0.2f, z),
                        kCampfireColor, 1.0f);
}

void DrawLevel(Graphics& graphics, float centerX, float centerZ)
{
    const int rows = LevelRows();
    const int cols = LevelCols();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (IsWall(LevelTile(row, col))) {
                const float x = static_cast<float>(col);
                const float z = static_cast<float>(rows - 1 - row);
                const float dx = x - centerX;
                const float dz = z - centerZ;
                if (dx * dx + dz * dz > kDrawDistance * kDrawDistance) {
                    continue;
                }
                graphics.DrawCube(DirectX::XMMatrixTranslation(x, 0.0f, z));
            }
        }
    }
}

bool FindOpenSpot(std::mt19937& random, float playerX, float playerZ, float nearest, float farthest, float& outX,
                  float& outZ)
{
    std::uniform_real_distribution<float> spotX(1.0f, static_cast<float>(LevelCols() - 2));
    std::uniform_real_distribution<float> spotZ(1.0f, static_cast<float>(LevelRows() - 2));
    for (int attempt = 0; attempt < 200; ++attempt) {
        const float x = spotX(random);
        const float z = spotZ(random);
        const float dx = x - playerX;
        const float dz = z - playerZ;
        const float distSq = dx * dx + dz * dz;

        if (distSq < nearest * nearest || distSq > farthest * farthest) {
            continue;
        }
        if (!IsOpen(x, z, 1.0f)) {
            continue;
        }
        outX = x;
        outZ = z;
        return true;
    }
    return false;
}

void MoveOrb(Orb& orb, std::mt19937& random, float playerX, float playerZ)
{
    FindOpenSpot(random, playerX, playerZ, kOrbNearest, kOrbFarthest, orb.x, orb.z);
}

std::vector<Orb> SpawnOrbs(std::mt19937& random, float playerX, float playerZ)
{
    std::vector<Orb> orbs = FindOrbs();
    for (int i = 0; i < kRandomOrbCount; ++i) {
        Orb orb{ playerX, playerZ };
        MoveOrb(orb, random, playerX, playerZ);
        orbs.push_back(orb);
    }
    return orbs;
}

std::vector<Enemy> SpawnEnemies(std::mt19937& random, float playerX, float playerZ)
{
    std::vector<Enemy> enemies = FindEnemies();
    for (int i = 0; i < kStartEnemyCount; ++i) {
        float x = 0.0f;
        float z = 0.0f;
        if (FindOpenSpot(random, playerX, playerZ, kStartEnemyNearest, kStartEnemyFarthest, x, z)) {
            enemies.emplace_back(x, z);
        }
    }
    return enemies;
}

bool IsTouchingOrb(const Orb& orb, float playerX, float playerZ)
{
    const float dx = playerX - orb.x;
    const float dz = playerZ - orb.z;
    const float reach = kPlayerRadius + kOrbRadius;
    const float distSq = dx * dx + dz * dz;
    return (distSq < reach * reach);
}

}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    Window window;
    if (!window.Create(instance, kWidth, kHeight, L"Afterflash")) {
        MessageBoxW(nullptr, L"Failed to create the window", L"Afterflash", MB_ICONERROR);
        return 1;
    }

    Graphics graphics;
    if (!graphics.Initialize(window.GetHandle(), kWidth, kHeight)) {
        return 1;
    }

    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
        return 1;
    }

    const std::wstring levelPath = ExecutableDirectory() + L"assets\\levels\\level.png";
    if (!LoadLevel(levelPath)) {
        MessageBoxW(nullptr, L"Failed to load the level", L"Afterflash", MB_ICONERROR);
        return 1;
    }
    std::random_device seedSource;
    std::mt19937 random(seedSource());
    GenerateProps(seedSource());

    Font font;
    if (!font.Load(graphics, ExecutableDirectory() + L"assets\\fonts\\Cinzel-Regular.ttf", L"Cinzel", 96)) {
        MessageBoxW(nullptr, L"Failed to load the font", L"Afterflash", MB_ICONERROR);
        return 1;
    }
    window.Show(showCommand);

    Timer timer;
    float playerX = 1.0f;
    float playerZ = 1.0f;
    FindStart('P', playerX, playerZ);
    float cameraX = playerX;
    float cameraZ = playerZ;

    std::vector<Enemy> enemies;

    std::vector<Orb> orbs = SpawnOrbs(random, playerX, playerZ);
    float candle = kStartCandle;
    float totalTime = 0.0f;
    float survivalTime = 0.0f;
    int orbCount = 0;
    float resultTime = 0.0f;
    float lightningTimer = 0.0f;
    float flash = 0.0f;
    float campfireX = playerX;
    float campfireZ = playerZ;

    Scene scene = Scene::Title;
    bool showDebug = false;
    float playerFacing = 0.0f;
    float walkTime = 0.0f;
    float fps = 0.0f;

    while (window.ProcessMessages()) {
        const float rawDt = timer.Tick();
        const float dt = std::min(rawDt, kMaxDeltaTime);
        if (rawDt > 0.0f) {
            fps += (1.0f / rawDt - fps) * 0.05f;
        }
        if (window.IsKeyPressed(VK_F1)) {
            showDebug = !showDebug;
        }
        totalTime += dt;
        flash = std::max(0.0f, flash - dt * kFlashFadeSpeed);

        switch (scene) {
        case Scene::Title: {
            const float centerX = (LevelCols() - 1) * 0.5f;
            const float centerZ = (LevelRows() - 1) * 0.5f;
            cameraX = centerX + std::sin(totalTime * 0.2f) * centerX * 0.6f;
            cameraZ = centerZ + std::sin(totalTime * 0.15f) * centerZ * 0.6f;
            if (window.IsKeyPressed(VK_F5) && LoadLevel(levelPath)) {
                GenerateProps(seedSource());
                enemies = SpawnEnemies(random, playerX, playerZ);
                orbs = SpawnOrbs(random, playerX, playerZ);
            }
            if (window.IsKeyPressed(VK_RETURN)) {
                GenerateProps(seedSource());
                FindStart('P', playerX, playerZ);
                enemies = SpawnEnemies(random, playerX, playerZ);
                orbs = SpawnOrbs(random, playerX, playerZ);
                candle = kStartCandle;
                survivalTime = 0.0f;
                orbCount = 0;
                lightningTimer = 0.0f;
                flash = 0.0f;
                campfireX = playerX;
                campfireZ = playerZ;
                scene = Scene::Playing;
            }
            break;
        }
        case Scene::Playing: {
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
                playerFacing = std::atan2(moveX, moveZ);
                walkTime += dt;
            }

            playerX += moveX * kPlayerSpeed * dt;
            playerZ += moveZ * kPlayerSpeed * dt;

            survivalTime += dt;
            lightningTimer += dt;
            if (lightningTimer >= kLightningInterval) {
                lightningTimer = 0.0f;
                flash = 1.0f;
                float spawnX = 0.0f;
                float spawnZ = 0.0f;
                if (enemies.size() < kMaxEnemies &&
                    FindOpenSpot(random, playerX, playerZ, kShadowNearest, kShadowFarthest, spawnX, spawnZ)) {
                    enemies.emplace_back(spawnX, spawnZ);
                }
            }

            const float campfireDx = playerX - campfireX;
            const float campfireDz = playerZ - campfireZ;
            const bool atCampfire = campfireDx * campfireDx + campfireDz * campfireDz < kCampfireRadius * kCampfireRadius;
            if (atCampfire) {
                candle += kRefuelSpeed * dt;
                candle = std::min(kMaxCandle, candle);
                for (Enemy& enemy : enemies) {
                    enemy.Alert(campfireX, campfireZ);
                }
            }

            candle -= dt;
            candle = std::max(0.0f, candle);

            CollideWithLevel(playerX, playerZ, kPlayerRadius);

            for (Enemy& enemy : enemies) {
                enemy.Update(playerX, playerZ, dt);
                if (enemy.IsTouching(playerX, playerZ, kPlayerRadius)) {
                    resultTime = 0.0f;
                    scene = Scene::Result;
                }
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
                    MoveOrb(orb, random, playerX, playerZ);
                    candle += kOrbCandle;
                    candle = std::min(kMaxCandle, candle);
                    orbCount += 1;
                }
            }
            break;
        }
        case Scene::Result:
            resultTime += dt;
            if (resultTime >= kFadeTime && window.IsKeyPressed(VK_RETURN)) {
                scene = Scene::Title;
            }
            break;
        }

        const int score = static_cast<int>(survivalTime) + orbCount * kOrbScore;

        float lightRadius = 0.0f;
        if (candle >= kLargeLightCandle) {
            lightRadius = kLargeLightRadius;
        } else if (candle >= kMediumLightCandle) {
            lightRadius = kMediumLightRadius;
        } else if (candle > 0.0f) {
            lightRadius = kSmallLightRadius;
        }

        const float bob = std::abs(std::sin(walkTime * 12.0f)) * 0.05f;
        const float wax = kMaxWax * candle / kMaxCandle;
        const float flameSize = lightRadius / kLargeLightRadius;

        float candleX = playerX;
        float candleY = bob + 0.3f + wax;
        float candleZ = playerZ;
        if (scene == Scene::Title) {
            candleX = cameraX;
            candleY = 0.5f;
            candleZ = cameraZ;
            lightRadius = kTitleLightRadius;
        }

        float fade = 1.0f;
        if (scene == Scene::Result) {
            fade = std::max(0.0f, 1.0f - resultTime / kFadeTime);
        }
        lightRadius *= fade;

        const float flicker = 1.0f + std::sin(totalTime * 7.0f) * 0.05f + std::sin(totalTime * 13.0f) * 0.03f;

        const float orbPulse = std::sin(totalTime * kPulseSpeed) * 0.5f + 0.5f;

        std::vector<PointLight> lights;
        lights.push_back({ { candleX, candleY, candleZ }, lightRadius, kCandleColor, fade * flicker });
        lights.push_back({ { campfireX, 0.3f, campfireZ }, kCampfireRadius + 1.5f, kCampfireColor,
                           (1.2f + std::sin(totalTime * 9.0f) * 0.1f) * fade });
        for (const Orb& orb : orbs) {
            if (orb.respawn > 0.0f) {
                continue;
            }
            const float dx = orb.x - cameraX;
            const float dz = orb.z - cameraZ;
            if (dx * dx + dz * dz > kDrawDistance * kDrawDistance) {
                continue;
            }
            lights.push_back({ { orb.x, 0.0f, orb.z }, kOrbLightRadius, kOrbColor, orbPulse * fade });
        }
        graphics.SetLights(lights);
        graphics.SetTime(totalTime);
        graphics.SetFlash(flash);

        graphics.SetView(DirectX::XMMatrixLookAtLH(
            DirectX::XMVectorSet(cameraX, kCameraHeight, cameraZ - kCameraBack, 0.0f),
            DirectX::XMVectorSet(cameraX, 0.0f, cameraZ, 0.0f),
            DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)));

        graphics.BeginFrame(kClearColor);
        DrawLevel(graphics, cameraX, cameraZ);
        DrawProps(graphics, cameraX, cameraZ);
        DrawCampfire(graphics, campfireX, campfireZ);
        DrawFloor(graphics);
        DrawOrbs(graphics, orbs, orbPulse);
        if (scene != Scene::Title) {
            DrawPlayer(graphics, playerX, playerZ, playerFacing, bob, wax, flameSize);
        }
        for (Enemy& enemy : enemies) {
            enemy.Draw(graphics);
        }
        const int sceneDrawCount = graphics.GetDrawCount();

        if (showDebug) {
            const std::string debugText = "FPS " + std::to_string(static_cast<int>(fps)) +
                                          "   DRAWS " + std::to_string(sceneDrawCount) +
                                          "   PROPS " + std::to_string(LevelProps().size());
            font.Draw(graphics, debugText, graphics.GetWidth() - font.Measure(debugText, 0.3f) - 30.0f, 20.0f,
                      0.3f, kHintColor);
        }

        switch (scene) {
        case Scene::Title: {
            const DirectX::XMFLOAT4 titleColor = { kTextColor.x, kTextColor.y, kTextColor.z, orbPulse * 0.5f + 0.5f };
            DrawCenteredText(graphics, font, "AFTERFLASH", 200.0f, 1.0f, titleColor);
            DrawCenteredText(graphics, font, "PRESS ENTER", 440.0f, 0.35f, kHintColor);
            break;
        }
        case Scene::Playing:
            font.Draw(graphics, "SCORE " + std::to_string(score), 30.0f, 20.0f, 0.35f, kTextColor);
            break;
        case Scene::Result: {
            const float textAlpha = 1.0f - fade;
            const DirectX::XMFLOAT4 resultColor = { kTextColor.x, kTextColor.y, kTextColor.z, textAlpha };
            const DirectX::XMFLOAT4 hintColor = { kHintColor.x, kHintColor.y, kHintColor.z, textAlpha };
            DrawCenteredText(graphics, font, "CAUGHT", 200.0f, 1.0f, resultColor);
            DrawCenteredText(graphics, font, "SCORE " + std::to_string(score), 340.0f, 0.5f, resultColor);
            DrawCenteredText(graphics, font, "PRESS ENTER", 440.0f, 0.35f, hintColor);
            break;
        }
        }

        if (!graphics.EndFrame()) {
            return 1;
        }
    }
    CoUninitialize();
    return window.GetExitCode();
}
