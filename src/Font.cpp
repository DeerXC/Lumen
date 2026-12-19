#include "Font.h"

#include <cstdint>
#include <vector>

#pragma comment(lib, "gdi32.lib")

namespace {

constexpr int kAtlasWidth = 1024;
constexpr int kPadding = 4;

}

bool Font::Load(Graphics& graphics, const std::wstring& path, const wchar_t* family, int pixelHeight)
{
    if (AddFontResourceExW(path.c_str(), FR_PRIVATE, nullptr) == 0) {
        return false;
    }

    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(-pixelHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, family);
    HGDIOBJ oldFont = SelectObject(dc, font);

    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    const int cellHeight = metrics.tmHeight + kPadding * 2;

    int cursorX = 0;
    int cursorY = 0;
    for (char c = kFirstChar; c <= kLastChar; ++c) {
        const wchar_t wide = static_cast<wchar_t>(c);
        SIZE size{};
        GetTextExtentPoint32W(dc, &wide, 1, &size);
        const int cellWidth = size.cx + kPadding * 2;
        if (cursorX + cellWidth > kAtlasWidth) {
            cursorX = 0;
            cursorY += cellHeight;
        }
        Glyph& glyph = m_glyphs[c - kFirstChar];
        glyph.x = static_cast<float>(cursorX);
        glyph.y = static_cast<float>(cursorY);
        glyph.width = static_cast<float>(cellWidth);
        glyph.height = static_cast<float>(cellHeight);
        glyph.advance = static_cast<float>(size.cx);
        cursorX += cellWidth;
    }
    const int atlasHeight = cursorY + cellHeight;

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = kAtlasWidth;
    info.bmiHeader.biHeight = -atlasHeight;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);

    bool ok = bitmap != nullptr && bits != nullptr;
    if (ok) {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        for (char c = kFirstChar; c <= kLastChar; ++c) {
            const wchar_t wide = static_cast<wchar_t>(c);
            const Glyph& glyph = m_glyphs[c - kFirstChar];
            TextOutW(dc, static_cast<int>(glyph.x) + kPadding, static_cast<int>(glyph.y) + kPadding, &wide, 1);
        }
        GdiFlush();

        const auto* source = static_cast<const std::uint8_t*>(bits);
        std::vector<std::uint8_t> rgba(static_cast<size_t>(kAtlasWidth) * atlasHeight * 4);
        for (size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i + 0] = 255;
            rgba[i + 1] = 255;
            rgba[i + 2] = 255;
            rgba[i + 3] = source[i + 1];
        }
        ok = graphics.CreateTexture(kAtlasWidth, atlasHeight, rgba.data(), m_texture);
    }

    SelectObject(dc, oldBitmap);
    SelectObject(dc, oldFont);
    if (bitmap) {
        DeleteObject(bitmap);
    }
    DeleteObject(font);
    DeleteDC(dc);
    RemoveFontResourceExW(path.c_str(), FR_PRIVATE, nullptr);

    m_atlasWidth = static_cast<float>(kAtlasWidth);
    m_atlasHeight = static_cast<float>(atlasHeight);
    m_padding = static_cast<float>(kPadding);
    return ok;
}

float Font::Measure(const std::string& text, float scale) const
{
    float width = 0.0f;
    for (char c : text) {
        if (c < kFirstChar || c > kLastChar) {
            continue;
        }
        width += m_glyphs[c - kFirstChar].advance * scale;
    }
    return width;
}

void Font::Draw(Graphics& graphics, const std::string& text, float x, float y, float scale,
                const DirectX::XMFLOAT4& color) const
{
    float cursor = x;
    for (char c : text) {
        if (c < kFirstChar || c > kLastChar) {
            continue;
        }
        const Glyph& glyph = m_glyphs[c - kFirstChar];

        const float u0 = glyph.x / m_atlasWidth;
        const float v0 = glyph.y / m_atlasHeight;
        const float u1 = (glyph.x + glyph.width) / m_atlasWidth;
        const float v1 = (glyph.y + glyph.height) / m_atlasHeight;

        graphics.DrawSprite(m_texture.Get(), cursor - m_padding * scale, y - m_padding * scale,
                            glyph.width * scale, glyph.height * scale, u0, v0, u1, v1, color);
        cursor += glyph.advance * scale;
    }
}
