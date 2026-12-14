#pragma once
// Grid.h: the dungeon floor as a 2D array of tiles, plus the small helpers every other
// map/AI file shares (Position, manhattan distance, the four walking directions).
// The grid is stored in one flat std::vector (not a vector of vectors) so it is simple and cache friendly.
// DSA: 2D grid stored as a flat array (row-major). Lookup by (x, y) is O(1).
//      Used by DungeonGenerator (carving), Pathfinding (BFS/DFS) and FogOfWar.
#include <vector>
#include <string>
#include <cstdlib>

// A tile coordinate. x grows to the right, y grows downwards.
struct Position { int x, y; };
inline bool operator==(Position a, Position b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(Position a, Position b) { return !(a == b); }
// Distance counting only horizontal + vertical steps (no diagonals), like our 4-direction movement.
inline int manhattan(Position a, Position b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

// What a tile is made of. STAIRS counts as walkable floor (see Grid::walkable).
enum TileType { WALL, FLOOR, STAIRS };

// One square of the map.
struct Tile {
    TileType type = WALL;
    bool seen = false;      // remembered (fog of war)
    bool visible = false;   // in view right now
};

// Flat array: tile (x, y) is tiles[y * w + x]. Origin is top-left.
class Grid {
public:
    int w = 0, h = 0;
    std::vector<Tile> tiles;
    // Resize and fill the whole map with fresh WALL tiles. O(w * h).
    void reset(int width, int height) { w = width; h = height; tiles.assign(w * h, Tile()); }
    // True if (x, y) lies on the map. Always check this before at() when the coordinate may be outside.
    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    // Can something stand here? Off-map counts as not walkable, so callers need no separate bounds check.
    bool walkable(int x, int y) const { return inBounds(x, y) && tiles[y * w + x].type != WALL; }
    // Direct access to a tile, O(1). No bounds check: the caller must pass a valid coordinate.
    Tile& at(int x, int y) { return tiles[y * w + x]; }
    const Tile& at(int x, int y) const { return tiles[y * w + x]; }
};

// The four neighbours of a tile: up, right, down, left. Loop k = 0..3 and add DX[k], DY[k].
const int DX[4] = { 0, 1, 0, -1 };
const int DY[4] = { -1, 0, 1, 0 };
