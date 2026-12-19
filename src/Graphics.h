#pragma once

#include <DirectXMath.h>
#include <array>
#include <vector>
#include <d3d11.h>
#include <wrl/client.h>

struct PointLight
{
    DirectX::XMFLOAT3 position;
    float radius;
    DirectX::XMFLOAT3 color;
    float intensity;
};

class Graphics
{
public:
    static constexpr int kMaxLights = 16;

    bool Initialize(HWND hwnd, int width, int height);

    void SetView(DirectX::FXMMATRIX view);
    void SetLights(const std::vector<PointLight>& lights);
    void SetTime(float time);
    void SetFlash(float flash);
    void BeginFrame(const float clearColor[4]);
    void DrawCube(DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color = { 0.8f, 0.8f, 0.8f },
                  float ambientScale = 1.0f);
    void DrawSphere(DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color, float emissive);
    bool CreateTexture(int width, int height, const void* rgba,
                       Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& texture);
    void DrawSprite(ID3D11ShaderResourceView* texture, float x, float y, float width, float height,
                    float u0, float v0, float u1, float v1, const DirectX::XMFLOAT4& color);
    float GetWidth() const;
    float GetHeight() const;
    int GetDrawCount() const;
    bool EndFrame();

private:
    bool CreateCube(HWND hwnd);
    bool CreateSphere(HWND hwnd);
    bool CreateSpritePipeline(HWND hwnd);
    void DrawMesh(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, UINT indexCount,
                  DirectX::FXMMATRIX world, const DirectX::XMFLOAT3& color, float emissive,
                  float ambientScale);

    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_rtv;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_depthBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_dsv;
    D3D11_VIEWPORT m_viewport{};
    DirectX::XMFLOAT4X4 m_view{ 1.0f, 0.0f, 0.0f, 0.0f,
                                0.0f, 1.0f, 0.0f, 0.0f,
                                0.0f, 0.0f, 1.0f, 0.0f,
                                0.0f, 0.0f, 0.0f, 1.0f };
    std::array<PointLight, kMaxLights> m_lights{};
    int m_lightCount = 0;
    float m_time = 0.0f;
    float m_flash = 0.0f;
    int m_drawCount = 0;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_inputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_indexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_sphereVertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_sphereIndexBuffer;
    UINT m_sphereIndexCount = 0;

    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_spriteVertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_spritePixelShader;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> m_spriteInputLayout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_spriteVertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_spriteIndexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_spriteConstantBuffer;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_spriteSampler;
    Microsoft::WRL::ComPtr<ID3D11BlendState> m_alphaBlend;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_noDepth;
};
