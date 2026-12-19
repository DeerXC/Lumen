#pragma once

#include <windows.h>

class Window
{
public:
    Window() = default;
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool Create(HINSTANCE instance, int width, int height, const wchar_t* title);
    void Show(int showCommand);

    bool ProcessMessages();

    HWND GetHandle() const { return m_hwnd; }
    int GetExitCode() const { return m_exitCode; }
    bool IsKeyDown(int key) const;
    bool IsKeyPressed(int key) const;

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HINSTANCE m_instance = nullptr;
    HWND m_hwnd = nullptr;
    int m_exitCode = 0;
    bool m_keys[256]{};
    bool m_previousKeys[256]{};
};
