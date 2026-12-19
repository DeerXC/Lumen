#pragma once

#include <string>
#include <vector>

struct TilePosition
{
    float x;
    float z;
};

bool LoadLevel(const std::wstring& path);
int LevelRows();
int LevelCols();
char LevelTile(int row, int col);
bool IsWall(char tile);
std::vector<TilePosition> FindTiles(char tile);
void FindStart(char tile, float& x, float& z);
void CollideWithLevel(float& x, float& z, float radius);
