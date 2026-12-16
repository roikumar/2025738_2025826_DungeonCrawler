// test_world.cpp: checks map generation, the search algorithms and fog of war.
//   - 1000 random dungeons (seeds 1..1000): every room, chest and the stairs must be reachable,
//     rooms must not overlap, and enemies must not spawn within 6 tiles of the start.
//   - Same seed must always give the same dungeon (the game relies on this for fixed seeds).
//   - BFS and DFS on a small hand-drawn map, then the fog of war.
// Build and run: g++ -std=c++17 tests/test_world.cpp -o test_world && ./test_world
//
// DSA: BSP tree (dungeon generator), BFS using Queue (bfsDistances, bfsSearch, updateFog),
//      DFS using Stack (dfsSearch).
#include "check.h"
#include "../src/map/DungeonGenerator.h"
#include "../src/map/FogOfWar.h"

// Builds a small test map from text: '#' is a wall, anything else is floor.
// Each string is one row, so rows[y][x] is the tile at column x, row y.
static Grid fromText(std::vector<std::string> rows) {
    Grid g; g.reset((int)rows[0].size(), (int)rows.size());
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) g.at(x, y).type = rows[y][x] == '#' ? WALL : FLOOR;
    return g;
}
int main() {
    // --- 1000 generated dungeons: the floor number cycles through 1..8 ---
    int retries = 0;                        // how many times the generator had to start over (printed below)
    for (unsigned seed = 1; seed <= 1000; seed++) {
        int floor = 1 + seed % 8;
        std::mt19937 rng(seed);
        DungeonPlan p = generateDungeon(floorSpec(floor), floor, 1.0f, rng);
        retries += p.attempts - 1;
        // BFS from the start: every tile that can be reached gets a distance, others stay -1
        std::vector<int> d = bfsDistances(p.grid, p.start);
        CHECK(d[p.stairs.y * p.grid.w + p.stairs.x] > 0);                                  // stairs reachable, and not at the start
        for (Position c : p.chests) CHECK(d[c.y * p.grid.w + c.x] >= 0);                   // every chest reachable
        for (const Room& r : p.rooms) CHECK(d[r.center().y * p.grid.w + r.center().x] >= 0);   // every room reachable
        for (const Spawn& s : p.spawns) CHECK(manhattan(s.pos, p.start) > 6 && p.grid.walkable(s.pos.x, s.pos.y));   // fair, valid spawns
        // no two rooms overlap: one must be completely left of, right of, above or below the other
        for (size_t i = 0; i < p.rooms.size(); i++)
            for (size_t j = i + 1; j < p.rooms.size(); j++) {
                const Room &a = p.rooms[i], &b = p.rooms[j];
                CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y);
            }
    }
    std::cout << "1000 seeds, regenerations needed: " << retries << "\n";

    // --- Determinism: two generators with the same seed must build the identical dungeon ---
    std::mt19937 r1(42), r2(42);
    DungeonPlan a = generateDungeon(floorSpec(1), 1, 1.0f, r1), b = generateDungeon(floorSpec(1), 1, 1.0f, r2);
    bool same = true;
    for (size_t i = 0; i < a.grid.tiles.size(); i++) same = same && a.grid.tiles[i].type == b.grid.tiles[i].type;
    CHECK(same && a.start == b.start && a.stairs == b.stairs);

    // --- Search on a hand-drawn map: ---
    // row 3 is reachable from row 1 only through the left column or the right column;
    // row 5 is a closed-off room that cannot be reached at all.
    Grid g = fromText({ "#######", "#.....#", "#.###.#", "#.....#", "#######", "#.....#", "#######" });
    SearchResult s = bfsSearch(g, { 1, 1 }, { 5, 3 });
    CHECK(s.found && s.pathLength == 6 && g.walkable(s.firstStep.x, s.firstStep.y));    // BFS: shortest path is 6 steps
    CHECK(dfsSearch(g, { 1, 1 }, { 5, 3 }).pathLength >= s.pathLength);                 // DFS finds a path, never a shorter one
    CHECK(bfsNextStep(g, { 1, 1 }, { 1, 5 }) == (Position{ 1, 1 }));    // unreachable: stays where it is

    // --- Fog of war: a big radius sees the whole connected area, a small one only nearby tiles ---
    updateFog(g, { 1, 1 }, 7);
    CHECK(g.at(5, 3).visible && g.at(0, 0).visible && !g.at(3, 5).seen);    // far floor and a wall seen; sealed room never seen
    updateFog(g, { 1, 1 }, 2);
    CHECK(g.at(3, 1).visible && !g.at(5, 3).visible && g.at(5, 3).seen);    // now out of view, but remembered
    REPORT("world");
}
