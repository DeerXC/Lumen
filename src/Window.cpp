#include "Window.h"

namespace {

constexpr wchar_t kClassName[] = L"LumenWindow";

}

Window::~Window()
{
    if (m_hwnd && IsWindow(m_hwnd)) {
        DestroyWindow(m_hwnd);
    }
    if (m_instance) {
        UnregisterClassW(kClassName, m_instance);
    }
}

bool Window::Create(HINSTANCE instance, int width, int height, const wchar_t* title)
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    if (!RegisterClassExW(&wc)) {
        return false;
    }
    m_instance = instance;

    const DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX);

    RECT rc{ 0, 0, width, height };
    if (!AdjustWindowRect(&rc, style, FALSE)) {
        return false;
    }

    m_hwnd = CreateWindowExW(0, kClassName, title, style,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top,
                             nullptr, nullptr, instance, nullptr);
    return m_hwnd != nullptr;
}

void Window::Show(int showCommand)
{
    ShowWindow(m_hwnd, showCommand);
}

bool Window::ProcessMessages()
{
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            m_exitCode = static_cast<int>(msg.wParam);
            return false;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
