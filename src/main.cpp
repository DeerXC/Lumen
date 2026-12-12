#include "Graphics.h"
#include "Window.h"

#include <chrono>

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kClearColor[4] = { 0.02f, 0.03f, 0.08f, 1.0f };
constexpr float kSpinSpeed = 1.0f;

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

    float angle = 0.0f;
    auto previous = std::chrono::steady_clock::now();

    while (window.ProcessMessages()) {
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::chrono::duration<float>(now - previous).count();
        previous = now;

        angle += kSpinSpeed * dt;

        graphics.BeginFrame(kClearColor);
        graphics.DrawCube(DirectX::XMMatrixRotationY(angle) * DirectX::XMMatrixTranslation(0.0f, 0.0f, 2.0f));
        graphics.DrawCube(DirectX::XMMatrixRotationY(angle) * DirectX::XMMatrixTranslation(0.5f, 0.0f, 3.5f));
        if (!graphics.EndFrame()) {
            return 1;
        }
    }
    return window.GetExitCode();
}
