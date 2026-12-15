#include "Graphics.h"

#include <DirectXMath.h>
#include <cstdint>
#include <cstdio>
#include <iterator>

#include "BasicPS.h"
#include "BasicVS.h"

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

struct Vertex
{
    float x, y, z;
    float nx, ny, nz;
};

struct Transform
{
    DirectX::XMFLOAT4X4 worldViewProj;
    DirectX::XMFLOAT4X4 world;
    DirectX::XMFLOAT3 lightPos;
    float lightRadius;
};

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

    D3D11_TEXTURE2D_DESC depthDesc{};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    hr = m_device->CreateTexture2D(&depthDesc, nullptr, &m_depthBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateTexture2D (depth)", hr);
        return false;
    }

    hr = m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr, &m_dsv);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateDepthStencilView", hr);
        return false;
    }

    m_viewport.Width = static_cast<float>(width);
    m_viewport.Height = static_cast<float>(height);
    m_viewport.MaxDepth = 1.0f;

    return CreateCube(hwnd);
}

bool Graphics::CreateCube(HWND hwnd)
{
    HRESULT hr = m_device->CreateVertexShader(g_BasicVS, sizeof(g_BasicVS), nullptr, &m_vertexShader);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateVertexShader", hr);
        return false;
    }

    hr = m_device->CreatePixelShader(g_BasicPS, sizeof(g_BasicPS), nullptr, &m_pixelShader);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreatePixelShader", hr);
        return false;
    }

    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = m_device->CreateInputLayout(layout, static_cast<UINT>(std::size(layout)),
                                     g_BasicVS, sizeof(g_BasicVS), &m_inputLayout);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateInputLayout", hr);
        return false;
    }

    const Vertex vertices[] = {
        { -0.5f,  0.5f, -0.5f,   0.0f,  0.0f, -1.0f },
        {  0.5f,  0.5f, -0.5f,   0.0f,  0.0f, -1.0f },
        {  0.5f, -0.5f, -0.5f,   0.0f,  0.0f, -1.0f },
        { -0.5f, -0.5f, -0.5f,   0.0f,  0.0f, -1.0f },

        {  0.5f,  0.5f,  0.5f,   0.0f,  0.0f,  1.0f },
        { -0.5f,  0.5f,  0.5f,   0.0f,  0.0f,  1.0f },
        { -0.5f, -0.5f,  0.5f,   0.0f,  0.0f,  1.0f },
        {  0.5f, -0.5f,  0.5f,   0.0f,  0.0f,  1.0f },

        { -0.5f,  0.5f,  0.5f,   0.0f,  1.0f,  0.0f },
        {  0.5f,  0.5f,  0.5f,   0.0f,  1.0f,  0.0f },
        {  0.5f,  0.5f, -0.5f,   0.0f,  1.0f,  0.0f },
        { -0.5f,  0.5f, -0.5f,   0.0f,  1.0f,  0.0f },

        { -0.5f, -0.5f, -0.5f,   0.0f, -1.0f,  0.0f },
        {  0.5f, -0.5f, -0.5f,   0.0f, -1.0f,  0.0f },
        {  0.5f, -0.5f,  0.5f,   0.0f, -1.0f,  0.0f },
        { -0.5f, -0.5f,  0.5f,   0.0f, -1.0f,  0.0f },

        { -0.5f,  0.5f,  0.5f,  -1.0f,  0.0f,  0.0f },
        { -0.5f,  0.5f, -0.5f,  -1.0f,  0.0f,  0.0f },
        { -0.5f, -0.5f, -0.5f,  -1.0f,  0.0f,  0.0f },
        { -0.5f, -0.5f,  0.5f,  -1.0f,  0.0f,  0.0f },

        {  0.5f,  0.5f, -0.5f,   1.0f,  0.0f,  0.0f },
        {  0.5f,  0.5f,  0.5f,   1.0f,  0.0f,  0.0f },
        {  0.5f, -0.5f,  0.5f,   1.0f,  0.0f,  0.0f },
        {  0.5f, -0.5f, -0.5f,   1.0f,  0.0f,  0.0f },
    };

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;

    hr = m_device->CreateBuffer(&bd, &initData, &m_vertexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (vertex)", hr);
        return false;
    }

    const uint16_t indices[] = {
         0,  1,  2,   2,  3,  0,
         4,  5,  6,   6,  7,  4,
         8,  9, 10,  10, 11,  8,
        12, 13, 14,  14, 15, 12,
        16, 17, 18,  18, 19, 16,
        20, 21, 22,  22, 23, 20,
    };

    D3D11_BUFFER_DESC ibDesc{};
    ibDesc.ByteWidth = sizeof(indices);
    ibDesc.Usage = D3D11_USAGE_IMMUTABLE;
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData{};
    ibData.pSysMem = indices;

    hr = m_device->CreateBuffer(&ibDesc, &ibData, &m_indexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (index)", hr);
        return false;
    }

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(Transform);
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

    hr = m_device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (constant)", hr);
        return false;
    }
    return true;
}

void Graphics::SetView(DirectX::FXMMATRIX view)
{
    DirectX::XMStoreFloat4x4(&m_view, view);
}

void Graphics::SetLight(const DirectX::XMFLOAT3& position, float radius)
{
    m_lightPos = position;
    m_lightRadius = radius;
}

void Graphics::BeginFrame(const float clearColor[4])
{
    m_context->OMSetRenderTargets(1, m_rtv.GetAddressOf(), m_dsv.Get());
    m_context->ClearRenderTargetView(m_rtv.Get(), clearColor);
    m_context->ClearDepthStencilView(m_dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
}

void Graphics::DrawCube(DirectX::FXMMATRIX world)
{
    const DirectX::XMMATRIX projection = DirectX::XMMatrixPerspectiveFovLH(
        DirectX::XMConvertToRadians(60.0f), m_viewport.Width / m_viewport.Height, 0.1f, 100.0f);
    const DirectX::XMMATRIX view = DirectX::XMLoadFloat4x4(&m_view);
    Transform transform{};
    DirectX::XMStoreFloat4x4(&transform.worldViewProj,
                             DirectX::XMMatrixTranspose(world * view * projection));
    DirectX::XMStoreFloat4x4(&transform.world, DirectX::XMMatrixTranspose(world));
    transform.lightPos = m_lightPos;
    transform.lightRadius = m_lightRadius;
    m_context->UpdateSubresource(m_constantBuffer.Get(), 0, nullptr, &transform, 0, 0);

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;

    m_context->IASetInputLayout(m_inputLayout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->IASetVertexBuffers(0, 1, m_vertexBuffer.GetAddressOf(), &stride, &offset);
    m_context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_context->RSSetViewports(1, &m_viewport);
    m_context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    m_context->PSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_context->IASetIndexBuffer(m_indexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);
    m_context->DrawIndexed(36, 0, 0);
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
