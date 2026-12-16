#pragma once
// BSPTree.h: Binary Space Partitioning. We cut the empty map into smaller and smaller
// rectangles, put one room in each smallest rectangle, then join neighbouring rooms with corridors.
// Splitting first guarantees that rooms never overlap and are spread over the whole floor.
// DSA: binary tree (BSPNode) built by recursive splitting, used in tryGenerate (DungeonGenerator.h).
// DSA: post-order DFS (recursion) in buildRooms: children are finished before their parent.
// DSA: singly linked list (LinkedList<Room*>) collects the rooms in the order they are created.
#include <random>
#include "Grid.h"
#include "../ds/LinkedList.h"

// A rectangular room in tile coordinates (x, y = top-left corner).
struct Room {
    int x, y, w, h;
    // The middle tile. Corridors start and end here so they always touch the room.
    Position center() const { return { x + w / 2, y + h / 2 }; }
};

// One node of the BSP tree. A leaf has no children and will hold one room.
struct BSPNode {
    int x, y, w, h;                  // the rectangle this node owns
    BSPNode* left = nullptr;         // two halves (both null for a leaf)
    BSPNode* right = nullptr;
    BSPNode(int x, int y, int w, int h) : x(x), y(y), w(w), h(h) {}
    // Deleting a node deletes its whole subtree recursively. O(number of nodes).
    ~BSPNode() { delete left; delete right; }
};

const int MIN_LEAF = 10;             // a leaf must be at least this wide and tall

// Random number 0..n-1. Used everywhere in the project so all randomness comes from one seeded generator
// (same seed gives the same dungeon). Slight modulo bias does not matter for a game.
inline int randInt(std::mt19937& rng, int n) { return (int)(rng() % (unsigned)n); }  // 0..n-1

// Recursively cut the rectangle of node n into two children. depth = how many more levels may be cut,
// so a tree of depth d has at most 2^d leaves (= rooms). O(number of nodes created).
inline void split(BSPNode* n, int depth, std::mt19937& rng) {
    // A side can only be cut if both halves can still be at least MIN_LEAF long.
    bool canV = n->w >= 2 * MIN_LEAF;
    bool canH = n->h >= 2 * MIN_LEAF;
    if (depth == 0 || (!canV && !canH)) return;           // base case: this node stays a leaf
    bool vertical = canV && (!canH || n->w > n->h);       // cut the longer side
    // "vertical" = a vertical cutting line, so the two halves sit left and right of each other.
    // The cut position is random but always leaves MIN_LEAF on both sides:
    // cut is in MIN_LEAF .. size - MIN_LEAF.
    if (vertical) {
        int cut = MIN_LEAF + randInt(rng, n->w - 2 * MIN_LEAF + 1);
        n->left  = new BSPNode(n->x,       n->y, cut,        n->h);
        n->right = new BSPNode(n->x + cut, n->y, n->w - cut, n->h);
    } else {
        // Horizontal cutting line: the halves are top and bottom.
        int cut = MIN_LEAF + randInt(rng, n->h - 2 * MIN_LEAF + 1);
        n->left  = new BSPNode(n->x, n->y,       n->w, cut);
        n->right = new BSPNode(n->x, n->y + cut, n->w, n->h - cut);
    }
    // Keep cutting each half (left subtree first, then right; the order matters for the seeded randomness).
    split(n->left, depth - 1, rng);
    split(n->right, depth - 1, rng);
}

// Turn every tile inside the room into FLOOR. O(room area).
inline void carveRoom(Grid& g, const Room& r) {
    for (int y = r.y; y < r.y + r.h; y++)
        for (int x = r.x; x < r.x + r.w; x++) g.at(x, y).type = FLOOR;
}

// Dig a 1-tile-wide path from a to b: first sideways along a's row, then up/down along b's column.
// The turn point is (b.x, a.y). It may run through other rooms, which is fine (more connections).
// O(distance between a and b).
inline void carveCorridor(Grid& g, Position a, Position b) {     // L-shape
    int x = a.x, y = a.y;
    g.at(x, y).type = FLOOR;
    while (x != b.x) { x += b.x > x ? 1 : -1; g.at(x, y).type = FLOOR; }   // horizontal leg
    while (y != b.y) { y += b.y > y ? 1 : -1; g.at(x, y).type = FLOOR; }   // vertical leg
}

// Post-order DFS: builds rooms in the leaves, joins the two halves on the way up.
// Returns one room that lies inside this subtree.
// Why this connects the whole map: each corridor joins a room from the left subtree to a room from the
// right subtree, and each subtree is already connected inside itself, so by induction every room is reachable.
// The Room objects are allocated with new and stored in `rooms`; the caller (tryGenerate) deletes them.
inline Room* buildRooms(BSPNode* n, Grid& g, LinkedList<Room*>& rooms, std::mt19937& rng) {
    if (!n->left) {
        // Leaf: pick a random room size and position that fits inside this leaf's rectangle
        // and leaves at least a 1-tile border, so rooms in neighbouring leaves never touch or overlap.
        int rw = 4 + randInt(rng, n->w - 5);              // width 4 .. n->w-2
        int rh = 4 + randInt(rng, n->h - 5);
        int rx = n->x + 1 + randInt(rng, n->w - rw - 1);
        int ry = n->y + 1 + randInt(rng, n->h - rh - 1);
        Room* r = new Room{ rx, ry, rw, rh };
        carveRoom(g, *r);
        rooms.pushBack(r);                                // O(1) thanks to the tail pointer
        return r;
    }
    // Inner node: finish both children first (post-order), then dig the corridor between one room of each.
    Room* a = buildRooms(n->left, g, rooms, rng);
    Room* b = buildRooms(n->right, g, rooms, rng);
    carveCorridor(g, a->center(), b->center());
    // Hand one of the two rooms up so the parent can connect to this subtree.
    return randInt(rng, 2) ? a : b;
}
