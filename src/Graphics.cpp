#include "Graphics.h"

#include <DirectXMath.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>

#include "BasicPS.h"
#include "BasicVS.h"
#include "SpritePS.h"
#include "SpriteVS.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

namespace {

void ReportFailure(HWND hwnd, const wchar_t* call, HRESULT hr)
{
    wchar_t text[256];
    swprintf_s(text, L"%s failed (HRESULT 0x%08X)", call, static_cast<unsigned>(hr));
    MessageBoxW(hwnd, text, L"Afterflash", MB_ICONERROR);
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
    DirectX::XMFLOAT3 color;
    float emissive;
    PointLight lights[Graphics::kMaxLights];
    int lightCount;
    float time;
    float ambientScale;
    float flash;
};

static_assert(sizeof(Transform) % 16 == 0);

struct SpriteVertex
{
    float x, y;
    float u, v;
};

struct SpriteConstants
{
    float screenWidth;
    float screenHeight;
    float padding[2];
    DirectX::XMFLOAT4 color;
};

static_assert(sizeof(SpriteConstants) % 16 == 0);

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
        OutputDebugStringW(L"[Afterflash] D3D11 debug layer not installed, continuing without it\n");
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

    return CreateCube(hwnd) && CreateSphere(hwnd) && CreateSpritePipeline(hwnd);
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

bool Graphics::CreateSphere(HWND hwnd)
{
    constexpr int kStacks = 12;
    constexpr int kSlices = 16;
    constexpr float kPi = 3.14159265f;

    std::vector<Vertex> vertices;
    for (int i = 0; i <= kStacks; ++i) {
        const float phi = kPi * static_cast<float>(i) / kStacks;
        for (int j = 0; j <= kSlices; ++j) {
            const float theta = 2.0f * kPi * static_cast<float>(j) / kSlices;
            const float nx = std::sin(phi) * std::cos(theta);
            const float ny = std::cos(phi);
            const float nz = std::sin(phi) * std::sin(theta);
            vertices.push_back({ nx * 0.5f, ny * 0.5f, nz * 0.5f, nx, ny, nz });
        }
    }

    std::vector<uint16_t> indices;
    for (int i = 0; i < kStacks; ++i) {
        for (int j = 0; j < kSlices; ++j) {
            const uint16_t a = static_cast<uint16_t>(i * (kSlices + 1) + j);
            const uint16_t b = static_cast<uint16_t>(a + 1);
            const uint16_t c = static_cast<uint16_t>(a + kSlices + 1);
            const uint16_t d = static_cast<uint16_t>(c + 1);
            indices.insert(indices.end(), { a, b, c, b, d, c });
        }
    }
    m_sphereIndexCount = static_cast<UINT>(indices.size());

    D3D11_BUFFER_DESC vbDesc{};
    vbDesc.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(Vertex));
    vbDesc.Usage = D3D11_USAGE_IMMUTABLE;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData{};
    vbData.pSysMem = vertices.data();

    HRESULT hr = m_device->CreateBuffer(&vbDesc, &vbData, &m_sphereVertexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (sphere vertex)", hr);
        return false;
    }

    D3D11_BUFFER_DESC ibDesc{};
    ibDesc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint16_t));
    ibDesc.Usage = D3D11_USAGE_IMMUTABLE;
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData{};
    ibData.pSysMem = indices.data();

    hr = m_device->CreateBuffer(&ibDesc, &ibData, &m_sphereIndexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (sphere index)", hr);
        return false;
    }
    return true;
}

bool Graphics::CreateSpritePipeline(HWND hwnd)
{
    HRESULT hr = m_device->CreateVertexShader(g_SpriteVS, sizeof(g_SpriteVS), nullptr, &m_spriteVertexShader);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateVertexShader (sprite)", hr);
        return false;
    }

    hr = m_device->CreatePixelShader(g_SpritePS, sizeof(g_SpritePS), nullptr, &m_spritePixelShader);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreatePixelShader (sprite)", hr);
        return false;
    }

    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    hr = m_device->CreateInputLayout(layout, static_cast<UINT>(std::size(layout)),
                                     g_SpriteVS, sizeof(g_SpriteVS), &m_spriteInputLayout);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateInputLayout (sprite)", hr);
        return false;
    }

    D3D11_BUFFER_DESC vbDesc{};
    vbDesc.ByteWidth = sizeof(SpriteVertex) * 4;
    vbDesc.Usage = D3D11_USAGE_DYNAMIC;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = m_device->CreateBuffer(&vbDesc, nullptr, &m_spriteVertexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (sprite vertex)", hr);
        return false;
    }

    const uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };
    D3D11_BUFFER_DESC ibDesc{};
    ibDesc.ByteWidth = sizeof(indices);
    ibDesc.Usage = D3D11_USAGE_IMMUTABLE;
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA ibData{};
    ibData.pSysMem = indices;
    hr = m_device->CreateBuffer(&ibDesc, &ibData, &m_spriteIndexBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (sprite index)", hr);
        return false;
    }

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(SpriteConstants);
    cbDesc.Usage = D3D11_USAGE_DEFAULT;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    hr = m_device->CreateBuffer(&cbDesc, nullptr, &m_spriteConstantBuffer);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBuffer (sprite constants)", hr);
        return false;
    }

    D3D11_SAMPLER_DESC samplerDesc{};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
    hr = m_device->CreateSamplerState(&samplerDesc, &m_spriteSampler);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateSamplerState", hr);
        return false;
    }

    D3D11_BLEND_DESC blendDesc{};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    hr = m_device->CreateBlendState(&blendDesc, &m_alphaBlend);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateBlendState", hr);
        return false;
    }

    D3D11_DEPTH_STENCIL_DESC depthDesc{};
    depthDesc.DepthEnable = FALSE;
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    depthDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
    hr = m_device->CreateDepthStencilState(&depthDesc, &m_noDepth);
    if (FAILED(hr)) {
        ReportFailure(hwnd, L"CreateDepthStencilState", hr);
        return false;
    }
    return true;
}

bool Graphics::CreateTexture(int width, int height, const void* rgba, ComPtr<ID3D11ShaderResourceView>& texture)
{
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = static_cast<UINT>(width);
    desc.Height = static_cast<UINT>(height);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA data{};
    data.pSysMem = rgba;
    data.SysMemPitch = static_cast<UINT>(width) * 4;

    ComPtr<ID3D11Texture2D> resource;
    HRESULT hr = m_device->CreateTexture2D(&desc, &data, &resource);
    if (FAILED(hr)) {
        ReportFailure(nullptr, L"CreateTexture2D (texture)", hr);
        return false;
    }
    hr = m_device->CreateShaderResourceView(resource.Get(), nullptr, &texture);
    if (FAILED(hr)) {
        ReportFailure(nullptr, L"CreateShaderResourceView", hr);
        return false;
    }
    return true;
}

void Graphics::DrawSprite(ID3D11ShaderResourceView* texture, float x, float y, float width, float height,
                          float u0, float v0, float u1, float v1, const DirectX::XMFLOAT4& color)
{
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(m_context->Map(m_spriteVertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        return;
    }
    const SpriteVertex vertices[] = {
        { x, y, u0, v0 },
        { x + width, y, u1, v0 },
        { x + width, y + height, u1, v1 },
        { x, y + height, u0, v1 },
    };
    std::memcpy(mapped.pData, vertices, sizeof(vertices));
    m_context->Unmap(m_spriteVertexBuffer.Get(), 0);

    SpriteConstants constants{};
    constants.screenWidth = m_viewport.Width;
    constants.screenHeight = m_viewport.Height;
    constants.color = color;
    m_context->UpdateSubresource(m_spriteConstantBuffer.Get(), 0, nullptr, &constants, 0, 0);

    const UINT stride = sizeof(SpriteVertex);
    const UINT offset = 0;
    m_context->IASetInputLayout(m_spriteInputLayout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->IASetVertexBuffers(0, 1, m_spriteVertexBuffer.GetAddressOf(), &stride, &offset);
    m_context->IASetIndexBuffer(m_spriteIndexBuffer.Get(), DXGI_FORMAT_R16_UINT, 0);
    m_context->VSSetShader(m_spriteVertexShader.Get(), nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, m_spriteConstantBuffer.GetAddressOf());
    m_context->RSSetViewports(1, &m_viewport);
    m_context->PSSetShader(m_spritePixelShader.Get(), nullptr, 0);
    m_context->PSSetConstantBuffers(0, 1, m_spriteConstantBuffer.GetAddressOf());
    m_context->PSSetShaderResources(0, 1, &texture);
    m_context->PSSetSamplers(0, 1, m_spriteSampler.GetAddressOf());
    m_context->OMSetBlendState(m_alphaBlend.Get(), nullptr, 0xFFFFFFFF);
    m_context->OMSetDepthStencilState(m_noDepth.Get(), 0);
    m_context->DrawIndexed(6, 0, 0);
}

float Graphics::GetWidth() const
{
    return m_viewport.Width;
}

float Graphics::GetHeight() const
{
    return m_viewport.Height;
}

void Graphics::SetView(DirectX::FXMMATRIX view)
{
    DirectX::XMStoreFloat4x4(&m_view, view);
}

void Graphics::SetTime(float time)
{
    m_time = time;
}

void Graphics::SetFlash(float flash)
{
    m_flash = flash;
}

void Graphics::SetLights(const std::vector<PointLight>& lights)
{
    m_lightCount = std::min(static_cast<int>(lights.size()), kMaxLights);
    for (int i = 0; i < m_lightCount; ++i) {
        m_lights[i] = lights[i];
    }
}

void Graphics::BeginFrame(const float clearColor[4])
{
    m_context->OMSetRenderTargets(1, m_rtv.GetAddressOf(), m_dsv.Get());
    m_context->ClearRenderTargetView(m_rtv.Get(), clearColor);
    m_context->ClearDepthStencilView(m_dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    m_drawCount = 0;
}

int Graphics::GetDrawCount() const
{
    return m_drawCount;
}

void Graphics::DrawCube(DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color, float ambientScale)
{
    DrawMesh(m_vertexBuffer.Get(), m_indexBuffer.Get(), 36, world, color, 0.0f, ambientScale);
}

void Graphics::DrawSphere(DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color, float emissive)
{
    DrawMesh(m_sphereVertexBuffer.Get(), m_sphereIndexBuffer.Get(), m_sphereIndexCount, world, color, emissive, 1.0f);
}

void Graphics::DrawMesh(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount,
                        DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color, float emissive,
                        float ambientScale)
{
    const DirectX::XMMATRIX projection = DirectX::XMMatrixPerspectiveFovLH(
        DirectX::XMConvertToRadians(60.0f), m_viewport.Width / m_viewport.Height, 0.1f, 100.0f);
    const DirectX::XMMATRIX view = DirectX::XMLoadFloat4x4(&m_view);
    Transform transform{};
    DirectX::XMStoreFloat4x4(&transform.worldViewProj,
                             DirectX::XMMatrixTranspose(world * view * projection));
    DirectX::XMStoreFloat4x4(&transform.world, DirectX::XMMatrixTranspose(world));
    for (int i = 0; i < m_lightCount; ++i) {
        transform.lights[i] = m_lights[i];
    }
    transform.lightCount = m_lightCount;
    transform.time = m_time;
    transform.flash = m_flash;
    transform.color = color;
    transform.emissive = emissive;
    transform.ambientScale = ambientScale;
    m_context->UpdateSubresource(m_constantBuffer.Get(), 0, nullptr, &transform, 0, 0);

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;

    m_context->IASetInputLayout(m_inputLayout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
    m_context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_context->RSSetViewports(1, &m_viewport);
    m_context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    m_context->PSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    m_context->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R16_UINT, 0);
    m_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    m_context->OMSetDepthStencilState(nullptr, 0);
    m_context->DrawIndexed(indexCount, 0, 0);
    ++m_drawCount;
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
