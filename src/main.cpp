#include "Graphics.h"
#include "Window.h"

#include <iterator>

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kClearColor[4] = { 0.02f, 0.03f, 0.08f, 1.0f };

constexpr const char* kLevel[] = {
    "##########",
    "#........#",
    "#..##....#",
    "#..#.....#",
    "#........#",
    "##########",
};

void DrawLevel(Graphics& graphics)
{
    const int rows = static_cast<int>(std::size(kLevel));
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

    while (window.ProcessMessages()) {
        graphics.SetView(DirectX::XMMatrixLookAtLH(
            DirectX::XMVectorSet(4.5f, 8.0f, -5.0f, 0.0f),
            DirectX::XMVectorSet(4.5f, 0.0f, 2.5f, 0.0f),
            DirectX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)));

        graphics.BeginFrame(kClearColor);
        DrawLevel(graphics);
        graphics.DrawCube(DirectX::XMMatrixScaling(10.0f, 0.1f, 6.0f) * DirectX::XMMatrixTranslation(4.5f, -0.55f, 2.5f));
        if (!graphics.EndFrame()) {
            return 1;
        }
    }
    return window.GetExitCode();
}
