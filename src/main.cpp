#include "Graphics.h"
#include "Window.h"

namespace {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr float kClearColor[4] = { 0.02f, 0.03f, 0.08f, 1.0f };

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
        graphics.BeginFrame(kClearColor);
        graphics.DrawTriangle();
        if (!graphics.EndFrame()) {
            return 1;
        }
    }
    return window.GetExitCode();
}
