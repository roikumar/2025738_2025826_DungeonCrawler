#pragma once
// DungeonGenerator.h: builds one complete floor: the map, the rooms and what is in them
// (start and stairs). The result is a DungeonPlan that World.h turns into a live floor.
// Everything random comes from one std::mt19937 seeded by the caller, so the same seed always gives
// the same floor. For that reason the ORDER of the random calls below must not change.
// DSA: BSP tree (BSPTree.h) splits the map into rooms; tryGenerate is the main user.
// DSA: BFS using Queue (bfsDistances in Pathfinding.h) checks that stairs and chests can be reached.
#include <random>
#include <vector>
#include <algorithm>
#include "BSPTree.h"
#include "../ai/Pathfinding.h"

enum RoomType { START_ROOM, EMPTY_ROOM, EXIT_ROOM };
const int FINAL_FLOOR = 8;           // the boss lives on this floor

// Size and difficulty settings of a floor: map width/height, how deep the BSP is cut
// (more depth = more, smaller rooms) and how many treasure chests to place.
struct FloorSpec { int w, h, depth; };
// Deeper floors are bigger and richer. Fields in order: w, h, depth, chests.
inline FloorSpec floorSpec(int floor) {
    if (floor <= 1) return { 60, 40, 4 };
    if (floor <= 3) return { 70, 50, 5 };
    if (floor <= 5) return { 90, 60, 6 };
    return { 110, 70, 6 };
}


// Everything the generator decides about one floor. It only holds data; no game objects are created here.
struct DungeonPlan {
    Grid grid;
    std::vector<Room> rooms;
    std::vector<RoomType> roomTypes;   // roomTypes[i] describes rooms[i]
    Position start{ 0, 0 }, stairs{ 0, 0 };
    int attempts = 0;                  // how many tries it took (tests print this)
};


// One attempt at making a floor. Returns false if the result is not usable (caller then tries again).
inline bool tryGenerate(DungeonPlan& p, FloorSpec spec, std::mt19937& rng) {
    // Start from a blank plan (the same plan object is reused across attempts).
    p.grid.reset(spec.w, spec.h);
    p.rooms.clear();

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

    p.roomTypes.assign(n, EMPTY_ROOM);
    p.roomTypes[0] = START_ROOM;
    p.roomTypes[exit] = EXIT_ROOM;




    // Step 5: solvability
    // The BSP corridors already join every room, so this should always pass; it is a safety net
    // (and the tests check the same rule). A failed floor is simply thrown away and regenerated.
    if (dist[p.stairs.y * spec.w + p.stairs.x] < 0) return false;
    return true;
}

// Make a floor, retrying with the next random numbers until tryGenerate succeeds (at most 100 attempts).
// p.attempts counts the tries; if all 100 fail the last plan is returned anyway.
inline DungeonPlan generateDungeon(FloorSpec spec, std::mt19937& rng) {
    DungeonPlan p;
    do { p.attempts++; } while (!tryGenerate(p, spec, rng) && p.attempts < 100);
    return p;
}
