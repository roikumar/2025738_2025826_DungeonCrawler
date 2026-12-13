#pragma once
// ============================================================================
// World.h - everything about the current run in one place
//
// The World owns the map, the player and everything that exists on the current
// floor. All the game rules (Actions.h, Combat.h) work on a World object. There
// is NO SFML in here, so the same World does not depend on any window code.
//
// DSA used here:
//   updateFog (BFS with queue)  - refreshFog(), see map/FogOfWar.h
//   generateDungeon (BSP tree)  - generateFloor(), see map/DungeonGenerator.h
// ============================================================================
#include <random>
#include <string>
#include <vector>
#include "../map/DungeonGenerator.h"
#include "../map/FogOfWar.h"
#include "../entities/Player.h"

struct World {
    std::mt19937 rng;                  // the one random generator (seeded, so runs can be repeated)
    unsigned seed = 0;
    int floor = 1;                     // current floor, 1 to 8
    Grid grid;                         // the tile map of this floor
    Player player;
    bool won = false;                  // set when the floor-8 boss dies
    int nextId = 1;                    // id given to the next enemy (the player is always 0)

    ~World() { clearFloor(); }         // free the enemies when the world is destroyed
    int sightRadius() const { return 7; }


    // Recalculate which tiles the player can see (BFS limited to the sight radius).
    void refreshFog() { updateFog(grid, player.pos, sightRadius()); }

    // Throw away everything that belongs to the current floor.
    void clearFloor() {
    }


    // Build the current floor. The random generator is re-seeded from the run seed
    // and the floor number, so the same seed always gives the same floor.
    void generateFloor() {
        clearFloor();
        rng.seed(seed + 7919u * floor);
        DungeonPlan p = generateDungeon(floorSpec(floor), rng);
        grid = p.grid;
        player.pos = p.start;
        refreshFog();
    }

    // Start a fresh run: reset the player to the starting values and build floor 1.
    void newRun(unsigned s) {
        seed = s; floor = 1;
        player.id = 0; player.alive = true;
        generateFloor();
    }
};
