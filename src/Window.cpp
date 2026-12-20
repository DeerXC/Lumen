#include "Window.h"

#include <algorithm>
#include <iterator>

#include <imm.h>

#pragma comment(lib, "imm32.lib")

namespace {

constexpr wchar_t kClassName[] = L"AfterflashWindow";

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
                             nullptr, nullptr, instance, this);
    if (!m_hwnd) {
        return false;
    }
    ImmAssociateContextEx(m_hwnd, nullptr, 0);
    return true;
}

void Window::Show(int showCommand)
{
    ShowWindow(m_hwnd, showCommand);
}

bool Window::ProcessMessages()
{
    std::copy(std::begin(m_keys), std::end(m_keys), std::begin(m_previousKeys));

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

bool Window::IsKeyDown(int key) const
{
    if (key < 0 || key >= 256) {
        return false;
    }
    return m_keys[key];
}

bool Window::IsKeyPressed(int key) const
{
    if (key < 0 || key >= 256) {
        return false;
    }
    return m_keys[key] && !m_previousKeys[key];
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }

    auto* window = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (window) {
        return window->HandleMessage(hwnd, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Window::HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_KEYDOWN:
        m_keys[wp] = true;
        return 0;
    case WM_KEYUP:
        m_keys[wp] = false;
        return 0;
    case WM_KILLFOCUS:
        std::fill(std::begin(m_keys), std::end(m_keys), false);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
