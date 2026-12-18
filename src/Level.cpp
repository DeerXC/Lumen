#include "Level.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

namespace {

constexpr const char* kLevel[] = {
    "####################",
    "#....#....E...#....#",
    "#.o..#...o....#..o.#",
    "#.........##.......#",
    "#....#...##...#....#",
    "##.###........###.##",
    "#......#....#......#",
    "#..o...#.##.#...o..#",
    "#......#....#......#",
    "##.###........###.##",
    "#....#...##...#....#",
    "#.........##.......#",
    "#.o..#....P...#..o.#",
    "####################",
};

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

int LevelRows()
{
    return static_cast<int>(std::size(kLevel));
}

int LevelCols()
{
    return static_cast<int>(std::strlen(kLevel[0]));
}

char LevelTile(int row, int col)
{
    return kLevel[row][col];
}

void FindStart(char tile, float& x, float& z)
{
    const int rows = LevelRows();
    const int cols = LevelCols();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (LevelTile(row, col) == tile) {
                x = static_cast<float>(col);
                z = static_cast<float>(rows - 1 - row);
                return;
            }
        }
    }
}

void CollideWithLevel(float& x, float& z, float radius)
{
    const int rows = LevelRows();
    const int cols = LevelCols();
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (LevelTile(row, col) == '#') {
                PushOutOfWall(x, z, radius, static_cast<float>(col), static_cast<float>(rows - 1 - row));
            }
        }
    }
}
