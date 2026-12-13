#pragma once
// FogOfWar.h: decides which tiles the player can see (milestone M9).
// Tiles never seen stay hidden; tiles seen before are remembered (drawn dimmer); tiles in view are drawn fully.
// Vision follows walking distance, not straight lines, so you cannot see through walls or around corners.
// DSA: BFS using Queue, limited to R steps. Used by updateFog, called from World::refreshFog after the player acts.
#include <vector>
#include "Grid.h"
#include "../ds/Queue.h"

// M9: BFS from the player, limited to R steps. Reached tiles and the walls
// touching them become visible.
// Cost: clearing the flags and the dist array are O(w * h); the BFS itself only touches the
// tiles within R steps (about R^2), so the BFS part is small. Queue enqueue/dequeue are O(1).
inline void updateFog(Grid& g, Position from, int R) {
    // Forget what was in view last turn. `seen` is never cleared: that is the map memory.
    for (Tile& t : g.tiles) t.visible = false;
    // dist[i] = steps from the player, -1 = not reached yet (doubles as the "visited" marker).
    std::vector<int> dist(g.w * g.h, -1);
    Queue<Position> q;
    dist[from.y * g.w + from.x] = 0;
    q.enqueue(from);
    while (!q.empty()) {
        Position c = q.dequeue();
        g.at(c.x, c.y).visible = g.at(c.x, c.y).seen = true;
        // Light up the walls around this tile (all 8 neighbours, diagonals too) so rooms get an outline.
        // Walls are only shown, never walked through: the search below does not continue into them.
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int nx = c.x + dx, ny = c.y + dy;
                if (g.inBounds(nx, ny) && g.at(nx, ny).type == WALL)
                    g.at(nx, ny).visible = g.at(nx, ny).seen = true;
            }
        int d = dist[c.y * g.w + c.x];
        if (d >= R) continue;                 // radius reached: show this tile but do not expand further
        // Spread to the four walking neighbours that are walkable and not yet reached.
        for (int k = 0; k < 4; k++) {
            int nx = c.x + DX[k], ny = c.y + DY[k];
            if (!g.walkable(nx, ny) || dist[ny * g.w + nx] != -1) continue;
            dist[ny * g.w + nx] = d + 1;
            q.enqueue({ nx, ny });
        }
    }
}
