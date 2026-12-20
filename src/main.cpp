#include "Campfire.h"
#include "Enemy.h"
#include "Font.h"
#include "Graphics.h"
#include "Level.h"
#include "Orbs.h"
#include "Player.h"
#include "Scenery.h"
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

constexpr float kCameraFollow = 5.0f;
constexpr float kCameraHeight = 4.7f;
constexpr float kCameraBack = 3.9f;
constexpr float kTitleLightRadius = 3.5f;
constexpr float kFadeTime = 2.0f;

constexpr float kLightningInterval = 15.0f;
constexpr float kFlashFadeSpeed = 1.5f;
constexpr float kPulseSpeed = 3.0f;

constexpr float kOrbCandle = 10.0f;
constexpr int kOrbScore = 10;
constexpr float kRefuelSpeed = 5.0f;
constexpr float kCampfireNearest = 6.0f;
constexpr float kCampfireFarthest = 10.0f;

constexpr int kStartEnemyCount = 8;
constexpr float kStartEnemyNearest = 18.0f;
constexpr float kStartEnemyFarthest = 40.0f;
constexpr float kShadowNearest = 12.0f;
constexpr float kShadowFarthest = 16.0f;
constexpr size_t kMaxEnemies = 14;

enum class Scene
{
    Title,
    Playing,
    Result,
};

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

DirectX::XMFLOAT4 WithAlpha(const DirectX::XMFLOAT4& color, float alpha)
{
    return { color.x, color.y, color.z, alpha };
}

std::vector<Enemy> SpawnEnemies(std::mt19937& random, float playerX, float playerZ)
{
    std::vector<Enemy> enemies;
    for (const TilePosition& position : FindTiles('E')) {
        enemies.emplace_back(position.x, position.z);
    }
    for (int i = 0; i < kStartEnemyCount; ++i) {
        float x = 0.0f;
        float z = 0.0f;
        if (FindOpenSpot(random, playerX, playerZ, kStartEnemyNearest, kStartEnemyFarthest, x, z)) {
            enemies.emplace_back(x, z);
        }
    }
    return enemies;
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

    Font font;
    if (!font.Load(graphics, ExecutableDirectory() + L"assets\\fonts\\Cinzel-Regular.ttf", L"Cinzel", 96)) {
        MessageBoxW(nullptr, L"Failed to load the font", L"Afterflash", MB_ICONERROR);
        return 1;
    }
    window.Show(showCommand);

    std::random_device seedSource;
    std::mt19937 random(seedSource());

    Timer timer;
    Player player;
    Campfire campfire;
    Orbs orbs;
    std::vector<Enemy> enemies;

    const auto startGame = [&]() {
        GenerateProps(seedSource());
        float startX = 1.0f;
        float startZ = 1.0f;
        FindStart('P', startX, startZ);
        player.Reset(startX, startZ);
        float campfireX = startX;
        float campfireZ = startZ;
        FindOpenSpot(random, startX, startZ, kCampfireNearest, kCampfireFarthest, campfireX, campfireZ);
        campfire.Place(campfireX, campfireZ);
        enemies = SpawnEnemies(random, startX, startZ);
        orbs.Spawn(random, startX, startZ);
    };
    startGame();

    float cameraX = player.GetX();
    float cameraZ = player.GetZ();
    Scene scene = Scene::Title;
    float totalTime = 0.0f;
    float survivalTime = 0.0f;
    int orbCount = 0;
    float resultTime = 0.0f;
    float lightningTimer = 0.0f;
    float flash = 0.0f;
    bool showDebug = false;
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
                startGame();
            }
            if (window.IsKeyPressed(VK_RETURN)) {
                startGame();
                survivalTime = 0.0f;
                orbCount = 0;
                lightningTimer = 0.0f;
                flash = 0.0f;
                scene = Scene::Playing;
            }
            break;
        }
        case Scene::Playing: {
            player.Update(window, dt);
            survivalTime += dt;

            lightningTimer += dt;
            if (lightningTimer >= kLightningInterval) {
                lightningTimer = 0.0f;
                flash = 1.0f;
                float spawnX = 0.0f;
                float spawnZ = 0.0f;
                if (enemies.size() < kMaxEnemies &&
                    FindOpenSpot(random, player.GetX(), player.GetZ(), kShadowNearest, kShadowFarthest, spawnX,
                                 spawnZ)) {
                    enemies.emplace_back(spawnX, spawnZ);
                }
            }

            if (campfire.Contains(player.GetX(), player.GetZ())) {
                player.AddCandle(kRefuelSpeed * dt);
                for (Enemy& enemy : enemies) {
                    enemy.Alert(campfire.GetX(), campfire.GetZ());
                }
            }

            for (Enemy& enemy : enemies) {
                enemy.Update(player.GetX(), player.GetZ(), dt);
                if (enemy.IsTouching(player.GetX(), player.GetZ(), Player::kRadius)) {
                    resultTime = 0.0f;
                    scene = Scene::Result;
                }
            }

            const int collected = orbs.Collect(random, player.GetX(), player.GetZ(), Player::kRadius, dt);
            player.AddCandle(collected * kOrbCandle);
            orbCount += collected;

            const float t = kCameraFollow * dt;
            cameraX = cameraX + (player.GetX() - cameraX) * t;
            cameraZ = cameraZ + (player.GetZ() - cameraZ) * t;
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

        float fade = 1.0f;
        if (scene == Scene::Result) {
            fade = std::max(0.0f, 1.0f - resultTime / kFadeTime);
        }
        const float flicker = 1.0f + std::sin(totalTime * 7.0f) * 0.05f + std::sin(totalTime * 13.0f) * 0.03f;
        const float orbPulse = std::sin(totalTime * kPulseSpeed) * 0.5f + 0.5f;

        std::vector<PointLight> lights;
        if (scene == Scene::Title) {
            lights.push_back({ { cameraX, 0.5f, cameraZ }, kTitleLightRadius, Player::kCandleColor, flicker });
        } else {
            lights.push_back(player.GetCandleLight(player.GetLightRadius() * fade, fade * flicker));
        }
        lights.push_back(campfire.GetLight(totalTime, fade));
        orbs.AddLights(lights, cameraX, cameraZ, orbPulse * fade);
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
        campfire.Draw(graphics);
        DrawFloor(graphics);
        orbs.Draw(graphics, orbPulse);
        if (scene != Scene::Title) {
            player.Draw(graphics, totalTime);
        }
        for (const Enemy& enemy : enemies) {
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
        case Scene::Title:
            DrawCenteredText(graphics, font, "AFTERFLASH", 200.0f, 1.0f, WithAlpha(kTextColor, orbPulse * 0.5f + 0.5f));
            DrawCenteredText(graphics, font, "PRESS ENTER", 440.0f, 0.35f, kHintColor);
            break;
        case Scene::Playing:
            font.Draw(graphics, "SCORE " + std::to_string(score), 30.0f, 20.0f, 0.35f, kTextColor);
            break;
        case Scene::Result: {
            const float textAlpha = 1.0f - fade;
            DrawCenteredText(graphics, font, "CAUGHT", 200.0f, 1.0f, WithAlpha(kTextColor, textAlpha));
            DrawCenteredText(graphics, font, "SCORE " + std::to_string(score), 340.0f, 0.5f,
                             WithAlpha(kTextColor, textAlpha));
            DrawCenteredText(graphics, font, "PRESS ENTER", 440.0f, 0.35f, WithAlpha(kHintColor, textAlpha));
            break;
        }
        }

        if (!graphics.EndFrame()) {
            CoUninitialize();
            return 1;
        }
    }
    CoUninitialize();
    return window.GetExitCode();
}
