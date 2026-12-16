#pragma once
// DungeonGenerator.h: builds one complete floor: the map, the rooms and what is in them
// (start, stairs, enemies and, from version 4, chests and loose items). The result is a DungeonPlan
// that World.h turns into a live floor.
// Everything random comes from one std::mt19937 seeded by the caller, so the same seed always gives
// the same floor. For that reason the ORDER of the random calls below must not change.
// DSA: BSP tree (BSPTree.h) splits the map into rooms; tryGenerate is the main user.
// DSA: BFS using Queue (bfsDistances in Pathfinding.h) checks that stairs and chests can be reached.
// DSA: Fisher-Yates shuffle (shuffleIndices) picks which rooms become treasure, combat or empty rooms.
#include <random>
#include <vector>
#include <algorithm>
#include "BSPTree.h"
#include "../ai/Pathfinding.h"
#include "../entities/Enemy.h"
#include "../items/Item.h"

enum RoomType { START_ROOM, COMBAT_ROOM, TREASURE_ROOM, EMPTY_ROOM, EXIT_ROOM };
const int FINAL_FLOOR = 8;           // the boss lives on this floor

// Size and difficulty settings of a floor: map width/height, how deep the BSP is cut
// (more depth = more, smaller rooms) and how many treasure chests to place.
struct FloorSpec { int w, h, depth, chests; };
// Deeper floors are bigger and richer. Fields in order: w, h, depth, chests.
inline FloorSpec floorSpec(int floor) {
    if (floor <= 1) return { 60, 40, 4, 3 };
    if (floor <= 3) return { 70, 50, 5, 5 };
    if (floor <= 5) return { 90, 60, 6, 8 };
    return { 110, 70, 6, 10 };
}

struct Chest { Position pos; bool opened; };          // a live chest (World keeps these in a linked list)
struct FloorItem { Position pos; ItemStack stack; };  // an item lying on the ground
struct Spawn { Position pos; EnemyType type; };       // where to create which enemy when the floor starts

// Everything the generator decides about one floor. It only holds data; no game objects are created here.
struct DungeonPlan {
    Grid grid;
    std::vector<Room> rooms;
    std::vector<RoomType> roomTypes;   // roomTypes[i] describes rooms[i]
    Position start{ 0, 0 }, stairs{ 0, 0 };
    std::vector<Position> chests;
    std::vector<FloorItem> loose;
    std::vector<Spawn> spawns;
    int attempts = 0;                  // how many tries it took (tests print this)
};

// Shuffle v in place with the Fisher-Yates algorithm: for each position i, swap it with a random
// position from i to the end. Every ordering is equally likely. O(n).
inline void shuffleIndices(std::vector<int>& v, std::mt19937& rng) {   // Fisher-Yates
    for (int i = 0; i + 1 < (int)v.size(); i++) std::swap(v[i], v[i + randInt(rng, (int)v.size() - i)]);
}

// Pick an enemy type with percentages (out of 100): orcs from floor 3 on, archers, otherwise goblins.
inline EnemyType randomEnemy(int floor, std::mt19937& rng) {
    int r = randInt(rng, 100);
    int orc = floor < 3 ? 0 : 8 + 3 * floor, archer = 25 + floor;   // no orcs on the first two floors
    return r < orc ? ORC : r < orc + archer ? ARCHER : GOBLIN;
}

// Is this tile already used by the start, the stairs, a chest, an enemy or a loose item?
// Linear scan over the lists, O(chests + spawns + items), which is tiny.
inline bool taken(const DungeonPlan& p, Position q) {
    if (q == p.start || q == p.stairs) return true;
    for (Position c : p.chests) if (c == q) return true;
    for (const Spawn& s : p.spawns) if (s.pos == q) return true;
    for (const FloorItem& f : p.loose) if (f.pos == q) return true;
    return false;
}

// A free tile inside the room, farther than minDist (Manhattan) from the start. Returns false if none found.
// Random guessing with a try limit is simpler than listing all free tiles and is fast enough.
inline bool freeTile(const DungeonPlan& p, const Room& r, int minDist, std::mt19937& rng, Position& out) {
    for (int tries = 0; tries < 60; tries++) {
        Position q{ r.x + randInt(rng, r.w), r.y + randInt(rng, r.h) };
        if (!taken(p, q) && manhattan(q, p.start) > minDist) { out = q; return true; }
    }
    return false;
}


// One attempt at making a floor. Returns false if the result is not usable (caller then tries again).
inline bool tryGenerate(DungeonPlan& p, FloorSpec spec, int floor, float countFactor, std::mt19937& rng) {
    // Start from a blank plan (the same plan object is reused across attempts).
    p.grid.reset(spec.w, spec.h);
    p.rooms.clear(); p.spawns.clear();
    p.chests.clear(); p.loose.clear();

    // Steps 1-2: split, then rooms and corridors
    BSPNode root(0, 0, spec.w, spec.h);                   // the root owns the whole map
    split(&root, spec.depth, rng);                        // step 1: BSP split
    LinkedList<Room*> list;
    buildRooms(&root, p.grid, list, rng);                 // step 2: one room per leaf + corridors
    // Copy the rooms from the linked list into a vector (easy indexing) and free the temporary heap objects.
    for (ListNode<Room*>* n = list.head; n; n = n->next) { p.rooms.push_back(*n->data); delete n->data; }
    int n = (int)p.rooms.size();
    if (n < 2) return false;                              // need at least a start room and an exit room

    // Step 3: extra loops
    // Random extra corridors between two rooms, so the map has loops and not only one route.
    int loops = 2 + randInt(rng, 2);
    for (int i = 0; i < loops; i++) {
        int a = randInt(rng, n), b = randInt(rng, n);
        if (a != b) carveCorridor(p.grid, p.rooms[a].center(), p.rooms[b].center());
    }

    // Step 4: start, then the farthest room gets the stairs
    p.start = p.rooms[0].center();
    // BFS from the start: dist[y * w + x] = number of steps to that tile, -1 if unreachable. O(w * h).
    std::vector<int> dist = bfsDistances(p.grid, p.start);
    // Pick the room whose centre is the most steps away, so the player has to cross the floor.
    int exit = 1, best = -1;
    for (int i = 1; i < n; i++) {
        Position c = p.rooms[i].center();
        if (dist[c.y * spec.w + c.x] > best) { best = dist[c.y * spec.w + c.x]; exit = i; }
    }
    p.stairs = p.rooms[exit].center();
    p.grid.at(p.stairs.x, p.stairs.y).type = STAIRS;

    // Give every other room a job. Shuffle their order first so the jobs are handed out randomly.
    std::vector<int> others;
    for (int i = 1; i < n; i++) if (i != exit) others.push_back(i);
    shuffleIndices(others, rng);
    p.roomTypes.assign(n, EMPTY_ROOM);
    p.roomTypes[0] = START_ROOM;
    p.roomTypes[exit] = EXIT_ROOM;
    // First `treasure` shuffled rooms get chests, then about two thirds of the remaining rooms are
    // combat rooms (integer maths, rounded up a little), and whatever is left stays empty.
    int treasure = std::min(spec.chests, (int)others.size());
    int combat = ((int)others.size() - treasure + 1) * 2 / 3;
    for (int k = 0; k < (int)others.size(); k++)
        p.roomTypes[others[k]] = k < treasure ? TREASURE_ROOM : k < treasure + combat ? COMBAT_ROOM : EMPTY_ROOM;

    // One chest per treasure room, on a random free tile (the first `treasure` entries of `others`).
    for (int k = 0; k < treasure; k++) {
        Position q;
        if (freeTile(p, p.rooms[others[k]], 0, rng, q)) p.chests.push_back(q);
    }

    // enemies
    // Total number of normal enemies grows with the floor and is scaled by the difficulty setting (countFactor).
    // The +0.5f rounds to the nearest whole number; there is always at least one.
    int total = std::max(1, (int)((3 + 2 * floor) * countFactor + 0.5f));
    std::vector<int> load(n, 0);                  // enemies placed per room (not read afterwards, only counted)
    // Try to place one enemy of type t in the given room. Does nothing if the quota is full or there is no free
    // tile at least 7 steps from the start (so the player is never attacked at the doorstep).
    auto spawnIn = [&](int room, EnemyType t) {
        Position q;
        if ((int)p.spawns.size() >= total || !freeTile(p, p.rooms[room], 6, rng, q)) return;
        p.spawns.push_back({ q, t });
        load[room]++;
    };
    if (floor == FINAL_FLOOR) {
        // The boss waits in the exit room. If no tile is free, give up and let the caller retry.
        Position q;
        if (!freeTile(p, p.rooms[exit], 6, rng, q)) return false;
        p.spawns.push_back({ q, BOSS });
        total++;                                   // the boss is extra
    }
    // Priorities: guards at the stairs first, then combat rooms, then some treasure rooms,
    // and finally random rooms until the quota is reached.
    int guards = 1 + randInt(rng, 2);
    for (int i = 0; i < guards; i++) spawnIn(exit, randomEnemy(floor, rng));
    for (int round = 0; round < 3; round++)        // combat rooms: 1 to 3 each
        for (int i : others)
            if (p.roomTypes[i] == COMBAT_ROOM) spawnIn(i, randomEnemy(floor, rng));
    for (int i : others)                           // some treasure rooms are guarded
        if (p.roomTypes[i] == TREASURE_ROOM && randInt(rng, 2)) spawnIn(i, randomEnemy(floor, rng));
    for (int tries = 0; tries < 500 && (int)p.spawns.size() < total; tries++)
        spawnIn(1 + randInt(rng, n - 1), randomEnemy(floor, rng));    // any room except the start room

    // empty rooms: a few coins or arrows
    for (int i : others) {
        if (p.roomTypes[i] != EMPTY_ROOM) continue;
        int drops = 1 + randInt(rng, 3);
        for (int d = 0; d < drops; d++) {
            Position q;
            if (!freeTile(p, p.rooms[i], 0, rng, q)) continue;
            // 50/50 coins (3..10) or arrows (1..4)
            ItemStack s = randInt(rng, 2) ? ItemStack{ COINS, 3 + randInt(rng, 8) }
                                          : ItemStack{ ARROWS, 1 + randInt(rng, 4) };
            p.loose.push_back({ q, s });
        }
    }

    // Step 5: solvability
    // The BSP corridors already join every room, so this should always pass; it is a safety net
    // (and the tests check the same rule). A failed floor is simply thrown away and regenerated.
    if (dist[p.stairs.y * spec.w + p.stairs.x] < 0) return false;
    for (Position c : p.chests) if (dist[c.y * spec.w + c.x] < 0) return false;
    return true;
}

// Make a floor, retrying with the next random numbers until tryGenerate succeeds (at most 100 attempts).
// p.attempts counts the tries; if all 100 fail the last plan is returned anyway.
inline DungeonPlan generateDungeon(FloorSpec spec, int floor, float countFactor, std::mt19937& rng) {
    DungeonPlan p;
    do { p.attempts++; } while (!tryGenerate(p, spec, floor, countFactor, rng) && p.attempts < 100);
    return p;
}
