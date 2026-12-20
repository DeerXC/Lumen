#include "Level.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

#include <wincodec.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")

using Microsoft::WRL::ComPtr;

namespace {

constexpr float kTreeSpacing = 1.6f;
constexpr float kRockSpacing = 2.0f;
constexpr float kOpenSpacing = 5.0f;
constexpr float kOpenPropChance = 0.05f;
constexpr float kStartClearRadius = 3.0f;
constexpr int kAttemptsPerTile = 3;
constexpr int kSpotAttempts = 200;
constexpr float kSpotClearance = 1.0f;

int levelRows = 0;
int levelCols = 0;
std::vector<char> levelTiles;
std::vector<Prop> levelProps;
std::vector<std::vector<int>> propCells;

int RowFromZ(float z)
{
    return levelRows - 1 - static_cast<int>(std::lround(z));
}

int ColFromX(float x)
{
    return static_cast<int>(std::lround(x));
}

bool InsideLevel(int row, int col)
{
    return row >= 0 && row < levelRows && col >= 0 && col < levelCols;
}

const std::vector<int>& PropsInCell(int row, int col)
{
    static const std::vector<int> empty;
    if (!InsideLevel(row, col)) {
        return empty;
    }
    return propCells[static_cast<size_t>(row) * levelCols + col];
}

bool TooClose(float x, float z, float minDistance)
{
    const int range = static_cast<int>(std::ceil(minDistance));
    const int row = RowFromZ(z);
    const int col = ColFromX(x);
    for (int r = row - range; r <= row + range; ++r) {
        for (int c = col - range; c <= col + range; ++c) {
            for (int index : PropsInCell(r, c)) {
                const Prop& other = levelProps[index];
                const float dx = x - other.x;
                const float dz = z - other.z;
                if (dx * dx + dz * dz < minDistance * minDistance) {
                    return true;
                }
            }
        }
    }
    return false;
}

void PushOutOfProp(float& x, float& z, float radius, const Prop& prop)
{
    const float dx = x - prop.x;
    const float dz = z - prop.z;
    const float distSq = dx * dx + dz * dz;
    const float reach = radius + prop.radius;
    if (distSq >= reach * reach || distSq == 0.0f) {
        return;
    }
    const float dist = std::sqrt(distSq);
    const float push = (reach - dist) / dist;
    x += dx * push;
    z += dz * push;
}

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
    if (r == 0 && g == 128 && b == 0) {
        return 'f';
    }
    if (r == 128 && g == 128 && b == 128) {
        return 'r';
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
    const int row = RowFromZ(z);
    const int col = ColFromX(x);
    for (int r = row - 2; r <= row + 2; ++r) {
        for (int c = col - 2; c <= col + 2; ++c) {
            if (IsWall(LevelTile(r, c))) {
                PushOutOfWall(x, z, radius, static_cast<float>(c), static_cast<float>(levelRows - 1 - r));
            }
            for (int index : PropsInCell(r, c)) {
                PushOutOfProp(x, z, radius, levelProps[index]);
            }
        }
    }
}

void GenerateProps(unsigned int seed)
{
    levelProps.clear();
    propCells.assign(static_cast<size_t>(levelRows) * levelCols, {});

    std::mt19937 random(seed);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    float startX = 0.0f;
    float startZ = 0.0f;
    FindStart('P', startX, startZ);

    const int attempts = levelRows * levelCols * kAttemptsPerTile;
    for (int i = 0; i < attempts; ++i) {
        const float x = unit(random) * (levelCols - 1);
        const float z = unit(random) * (levelRows - 1);
        const int row = RowFromZ(z);
        const int col = ColFromX(x);
        const char tile = LevelTile(row, col);

        Prop prop{};
        prop.x = x;
        prop.z = z;
        prop.rotation = unit(random) * 6.28f;
        prop.tilt = (unit(random) - 0.5f) * 0.3f;
        prop.scale = 0.8f + unit(random) * 0.5f;

        float minDistance = 0.0f;
        if (tile == 'f') {
            prop.type = PropType::Tree;
            minDistance = kTreeSpacing;
        } else if (tile == 'r') {
            prop.type = PropType::Rock;
            minDistance = kRockSpacing;
        } else if (tile == '.' && unit(random) < kOpenPropChance) {
            prop.type = unit(random) < 0.5f ? PropType::Tree : PropType::Rock;
            minDistance = kOpenSpacing;
        } else {
            continue;
        }
        prop.radius = (prop.type == PropType::Tree ? 0.25f : 0.5f) * prop.scale;

        const float startDx = x - startX;
        const float startDz = z - startZ;
        if (startDx * startDx + startDz * startDz < kStartClearRadius * kStartClearRadius) {
            continue;
        }

        if (TooClose(x, z, minDistance)) {
            continue;
        }

        propCells[static_cast<size_t>(row) * levelCols + col].push_back(static_cast<int>(levelProps.size()));
        levelProps.push_back(prop);
    }
}

bool IsOpen(float x, float z, float clearance)
{
    if (IsWall(LevelTile(RowFromZ(z), ColFromX(x)))) {
        return false;
    }
    return !TooClose(x, z, clearance);
}

bool FindOpenSpot(std::mt19937& random, float centerX, float centerZ, float nearest, float farthest, float& outX,
                  float& outZ)
{
    std::uniform_real_distribution<float> spotX(1.0f, static_cast<float>(levelCols - 2));
    std::uniform_real_distribution<float> spotZ(1.0f, static_cast<float>(levelRows - 2));
    for (int attempt = 0; attempt < kSpotAttempts; ++attempt) {
        const float x = spotX(random);
        const float z = spotZ(random);
        const float dx = x - centerX;
        const float dz = z - centerZ;
        const float distSq = dx * dx + dz * dz;
        if (distSq < nearest * nearest || distSq > farthest * farthest) {
            continue;
        }
        if (!IsOpen(x, z, kSpotClearance)) {
            continue;
        }
        outX = x;
        outZ = z;
        return true;
    }
    return false;
}

const std::vector<Prop>& LevelProps()
{
    return levelProps;
}
