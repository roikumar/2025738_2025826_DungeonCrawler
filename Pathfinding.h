#pragma once
// Pathfinding.h: finding routes across the grid. Used for level generation checks, enemy chasing and the bot.
// All searches move in 4 directions (up, down, left, right) over walkable tiles (floor and stairs).
// DSA: BFS using Queue. bfsDistances (generator reachability check and Bot goal choice)
//      and bfsSearch (enemy chase in Combat.h, Bot walking). BFS finds a shortest path.
// DSA: iterative DFS using Stack. dfsSearch (only compared with BFS in the tests and benchmark;
//      it finds *a* path, not necessarily the shortest).
#include <vector>
#include "../map/Grid.h"
#include "../ds/Queue.h"
#include "../ds/Stack.h"

// Distance from `from` to every tile (-1 = unreachable).
// The result is a flat array indexed like the grid: dist[y * g.w + x]. O(w * h) time and memory.
// Also used as a connectivity test: a tile with distance -1 cannot be reached from `from`.
inline std::vector<int> bfsDistances(const Grid& g, Position from) {
    std::vector<int> dist(g.w * g.h, -1);
    Queue<Position> q;                    // FIFO queue = tiles waiting to be expanded, nearest first
    dist[from.y * g.w + from.x] = 0;
    q.enqueue(from);
    while (!q.empty()) {
        Position cur = q.dequeue();
        for (int d = 0; d < 4; d++) {
            int nx = cur.x + DX[d], ny = cur.y + DY[d];
            // Skip walls / off-map tiles and tiles that already have a distance.
            if (!g.walkable(nx, ny) || dist[ny * g.w + nx] != -1) continue;
            dist[ny * g.w + nx] = dist[cur.y * g.w + cur.x] + 1;   // one step further than its parent
            q.enqueue({ nx, ny });
        }
    }
    return dist;
}

// What a path search reports back.
struct SearchResult {
    bool found = false;
    int pathLength = -1;
    int visited = 0;                  // tiles expanded
    Position firstStep{ 0, 0 };       // equals `from` if there is no path
    std::vector<Position> explored;   // for the F1 debug view
};

// Walk the parent links backwards from `to` to `from` to measure the path and find its first step.
// parent[i] holds the tile we came from when we first reached tile i. O(path length).
inline void tracePath(const Grid& g, const std::vector<Position>& parent,
                      Position from, Position to, SearchResult& r) {
    r.found = true;
    r.pathLength = 0;
    // Going backwards, the last tile visited before reaching `from` is the first step of the path.
    // (If from == to the loop does not run: length 0 and firstStep stays `from`.)
    for (Position p = to; p != from; p = parent[p.y * g.w + p.x]) {
        r.firstStep = p;
        r.pathLength++;
    }
}

// Breadth-first search: finds a shortest path. limit = max tiles expanded (0 = none).
// BFS explores tiles in rings of equal distance, so the first time it reaches `to` is via a shortest path.
// O(w * h) worst case; the limit caps the work, which keeps enemy chasing cheap on big floors
// (if the limit is hit before `to` is reached, found stays false).
inline SearchResult bfsSearch(const Grid& g, Position from, Position to, int limit = 0) {
    SearchResult r;
    r.firstStep = from;
    std::vector<char> seen(g.w * g.h, 0);               // queued before? (stops us queuing a tile twice)
    std::vector<Position> parent(g.w * g.h, from);      // where each tile was reached from
    Queue<Position> q;
    seen[from.y * g.w + from.x] = 1;
    q.enqueue(from);
    while (!q.empty() && (limit == 0 || r.visited < limit)) {
        Position cur = q.dequeue();
        r.visited++;
        r.explored.push_back(cur);                      // remembered only for the debug overlay
        if (cur == to) { tracePath(g, parent, from, to, r); break; }
        for (int d = 0; d < 4; d++) {
            int nx = cur.x + DX[d], ny = cur.y + DY[d];
            if (!g.walkable(nx, ny) || seen[ny * g.w + nx]) continue;
            seen[ny * g.w + nx] = 1;
            parent[ny * g.w + nx] = cur;
            q.enqueue({ nx, ny });
        }
    }
    return r;
}

// Just the first tile to step on to get from `from` towards `to` (`from` itself if there is no path).
inline Position bfsNextStep(const Grid& g, Position from, Position to, int limit = 0) {
    return bfsSearch(g, from, to, limit).firstStep;
}

// Iterative depth-first search with an explicit stack: finds *a* path.
// DFS dives down one corridor as far as it can before trying alternatives, so the path it finds
// can be much longer than the BFS one. Explicit stack instead of recursion: a big map would overflow
// the call stack. O(w * h): every tile is expanded once, and at most 4 entries are pushed per expansion.
inline SearchResult dfsSearch(const Grid& g, Position from, Position to) {
    struct Step { Position p, parent; };    // a tile plus the tile that pushed it
    SearchResult r;
    r.firstStep = from;
    std::vector<char> seen(g.w * g.h, 0);               // expanded already?
    std::vector<Position> parent(g.w * g.h, from);
    Stack<Step> s;
    s.push({ from, from });
    while (!s.empty()) {
        Step cur = s.pop();
        int i = cur.p.y * g.w + cur.p.x;
        // A tile can be pushed several times before it is popped; only the first pop counts.
        // That is also why `parent` is written here (when expanded), not when pushed.
        if (seen[i]) continue;
        seen[i] = 1;
        parent[i] = cur.parent;
        r.visited++;
        r.explored.push_back(cur.p);
        if (cur.p == to) { tracePath(g, parent, from, to, r); break; }
        for (int d = 0; d < 4; d++) {
            int nx = cur.p.x + DX[d], ny = cur.p.y + DY[d];
            if (g.walkable(nx, ny) && !seen[ny * g.w + nx]) s.push({ { nx, ny }, cur.p });
        }
    }
    return r;
}
