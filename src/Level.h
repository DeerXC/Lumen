#pragma once

int LevelRows();
int LevelCols();
char LevelTile(int row, int col);
void FindStart(char tile, float& x, float& z);
void CollideWithLevel(float& x, float& z, float radius);
