#pragma once
// Entity.h: the base struct shared by everything that takes turns (the player and the
// enemies). It holds the stats both kinds need, so the turn scheduler can treat them alike.
//
// Used by: Player (entities/Player.h), Enemy (entities/Enemy.h), and TurnManager
// (systems/TurnManager.h), which stores Entity pointers in its min-heap.
// DSA: none directly. Entity is what the min-heap schedules (see ds/MinHeap.h).
#include "../map/Grid.h"

// Common data of a character on the map.
struct Entity {
    int id = 0;                          // unique id; also the tie-breaker in the turn heap
    Position pos{ 0, 0 };                // tile coordinates on the grid
    int hp = 1, maxHp = 1;               // current and maximum health
    int attack = 0, defense = 0;         // damage dealt and damage soaked up (see Combat::damage)
    int speed = 10;                      // higher speed = acts more often (TurnManager waits 1000 / speed)
    bool alive = true;                   // dead entities are skipped by the turn manager, then deleted
    // Virtual, so that deleting a derived object through an Entity* pointer is safe.
    // The turn manager and the heap only ever see Entity* pointers.
    virtual ~Entity() = default;
};
