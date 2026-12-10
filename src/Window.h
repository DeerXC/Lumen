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

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HINSTANCE m_instance = nullptr;
    HWND m_hwnd = nullptr;
    int m_exitCode = 0;
};
