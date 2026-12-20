#pragma once

#include <string>
#include <vector>

struct TilePosition
{
    float x;
    float z;
};

enum class PropType
{
    Tree,
    Rock,
};

struct Prop
{
    PropType type;
    float x;
    float z;
    float radius;
    float rotation;
    float tilt;
    float scale;
};

bool LoadLevel(const std::wstring& path);
int LevelRows();
int LevelCols();
char LevelTile(int row, int col);
bool IsWall(char tile);
std::vector<TilePosition> FindTiles(char tile);
void FindStart(char tile, float& x, float& z);
void CollideWithLevel(float& x, float& z, float radius);
void GenerateProps(unsigned int seed);
bool IsOpen(float x, float z, float clearance);
const std::vector<Prop>& LevelProps();
