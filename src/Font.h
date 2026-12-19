#pragma once

#include "Graphics.h"

#include <array>
#include <string>

class Font
{
public:
    bool Load(Graphics& graphics, const std::wstring& path, const wchar_t* family, int pixelHeight);

    float Measure(const std::string& text, float scale) const;
    void Draw(Graphics& graphics, const std::string& text, float x, float y, float scale,
              const DirectX::XMFLOAT4& color) const;

private:
    struct Glyph
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        float advance = 0.0f;
    };

    static constexpr char kFirstChar = ' ';
    static constexpr char kLastChar = '~';

    std::array<Glyph, kLastChar - kFirstChar + 1> m_glyphs{};
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;
    float m_atlasWidth = 0.0f;
    float m_atlasHeight = 0.0f;
    float m_padding = 0.0f;
};
