#include "Level.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <wincodec.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")

using Microsoft::WRL::ComPtr;

namespace {

int levelRows = 0;
int levelCols = 0;
std::vector<char> levelTiles;

char TileFromColor(std::uint8_t r, std::uint8_t g, std::uint8_t b)
{
    if (r == 0 && g == 0 && b == 0) {
        return '#';
    }
    if (r == 255 && g == 200 && b == 0) {
        return 'o';
    }
    if (r == 0 && g == 100 && b == 255) {
        return 'P';
    }
    if (r == 255 && g == 0 && b == 0) {
        return 'E';
    }
    return '.';
}

void PushOutOfWall(float& x, float& z, float radius, float wallX, float wallZ)
{
    const float closestX = std::clamp(x, wallX - 0.5f, wallX + 0.5f);
    const float closestZ = std::clamp(z, wallZ - 0.5f, wallZ + 0.5f);

    const float dx = x - closestX;
    const float dz = z - closestZ;
    const float distSq = dx * dx + dz * dz;

    if (distSq >= radius * radius || distSq == 0.0f) {
        return;
    }

    const float dist = std::sqrt(distSq);
    const float push = (radius - dist) / dist;
    x += dx * push;
    z += dz * push;
}

}

bool LoadLevel(const std::wstring& path)
{
    ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        return false;
    }

    ComPtr<IWICBitmapDecoder> decoder;
    hr = factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                            WICDecodeMetadataCacheOnDemand, &decoder);
    if (FAILED(hr)) {
        return false;
    }

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr)) {
        return false;
    }

    ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(&converter);
    if (FAILED(hr)) {
        return false;
    }
    hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                               nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) {
        return false;
    }

    UINT width = 0;
    UINT height = 0;
    hr = converter->GetSize(&width, &height);
    if (FAILED(hr) || width == 0 || height == 0) {
        return false;
    }

    std::vector<std::uint8_t> pixels(static_cast<size_t>(width) * height * 4);
    hr = converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data());
    if (FAILED(hr)) {
        return false;
    }

    levelCols = static_cast<int>(width);
    levelRows = static_cast<int>(height);
    levelTiles.resize(static_cast<size_t>(width) * height);
    for (size_t i = 0; i < levelTiles.size(); ++i) {
        levelTiles[i] = TileFromColor(pixels[i * 4 + 0], pixels[i * 4 + 1], pixels[i * 4 + 2]);
    }
    return true;
}

int LevelRows()
{
    return levelRows;
}

int LevelCols()
{
    return levelCols;
}

char LevelTile(int row, int col)
{
    if (row < 0 || row >= levelRows || col < 0 || col >= levelCols) {
        return '#';
    }
    return levelTiles[static_cast<size_t>(row) * levelCols + col];
}

bool IsWall(char tile)
{
    return tile == '#';
}

std::vector<TilePosition> FindTiles(char tile)
{
    std::vector<TilePosition> positions;
    for (int row = 0; row < levelRows; ++row) {
        for (int col = 0; col < levelCols; ++col) {
            if (LevelTile(row, col) == tile) {
                positions.push_back({ static_cast<float>(col), static_cast<float>(levelRows - 1 - row) });
            }
        }
    }
    return positions;
}

void FindStart(char tile, float& x, float& z)
{
    const std::vector<TilePosition> positions = FindTiles(tile);
    if (!positions.empty()) {
        x = positions[0].x;
        z = positions[0].z;
    }
}

void CollideWithLevel(float& x, float& z, float radius)
{
    for (int row = 0; row < levelRows; ++row) {
        for (int col = 0; col < levelCols; ++col) {
            if (IsWall(LevelTile(row, col))) {
                PushOutOfWall(x, z, radius, static_cast<float>(col), static_cast<float>(levelRows - 1 - row));
            }
        }
    }
}
