#pragma once

#include "Graphics.h"

constexpr float kDrawDistance = 16.0f;
constexpr DirectX::XMFLOAT3 kRockColor = { 0.35f, 0.35f, 0.38f };

bool IsWithinDrawDistance(float x, float z, float centerX, float centerZ);
void DrawLevel(Graphics& graphics, float centerX, float centerZ);
void DrawProps(Graphics& graphics, float centerX, float centerZ);
void DrawFloor(Graphics& graphics);
