#pragma once

#include <d3d11.h>
#include <wrl/client.h>

class Graphics
{
public:
    bool Initialize(HWND hwnd, int width, int height);

    void BeginFrame(const float clearColor[4]);
    bool EndFrame();

private:
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_rtv;
};
