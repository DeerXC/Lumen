#include "Graphics.h"

#include <cstdio>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

namespace {

void ReportFailure(HWND hwnd, const wchar_t* call, HRESULT hr)
{
    wchar_t text[256];
    swprintf_s(text, L"%s failed (HRESULT 0x%08X)", call, static_cast<unsigned>(hr));
    MessageBoxW(hwnd, text, L"Lumen", MB_ICONERROR);
}

}

bool Graphics::Initialize(HWND hwnd, int width, int height)
{
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = width;
    sd.BufferDesc.Height = height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    auto create = [&](UINT createFlags) {
        return D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createFlags,
            nullptr, 0, D3D11_SDK_VERSION,
            &sd, &m_swapChain, &m_device, nullptr, &m_context);
    };

    HRESULT hr = create(flags);
    if (hr == DXGI_ERROR_SDK_COMPONENT_MISSING && (flags & D3D11_CREATE_DEVICE_DEBUG)) {
        OutputDebugStringW(L"[Lumen] D3D11 debug layer not installed, continuing without it\n");
        hr = create(flags & ~D3D11_CREATE_DEVICE_DEBUG);
    }
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"D3D11CreateDeviceAndSwapChain", hr);
        return false;
    }

    ComPtr<ID3D11Texture2D> backBuffer;
    hr = m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"IDXGISwapChain::GetBuffer", hr);
        return false;
    }

    hr = m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_rtv);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateRenderTargetView", hr);
        return false;
    }
    return true;
}

void Graphics::BeginFrame(const float clearColor[4])
{
    m_context->OMSetRenderTargets(1, m_rtv.GetAddressOf(), nullptr);
    m_context->ClearRenderTargetView(m_rtv.Get(), clearColor);
}

bool Graphics::EndFrame()
{
    const HRESULT hr = m_swapChain->Present(1, 0);
    if (FAILED(hr)) {
        ReportFailure(nullptr, L"IDXGISwapChain::Present", hr);
        return false;
    }
    return true;
}
