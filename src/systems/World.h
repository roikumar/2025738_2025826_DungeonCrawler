#pragma once
// ============================================================================
// World.h - everything about the current run in one place
//
// The World owns the map, the player, the enemies, the chests and items on the
// floor, the turn scheduler, the message log and the undo history. All the
// game rules (Actions.h, Combat.h) work on a World object. There is NO SFML in
// here, so the same World runs in the console version and in the tests.
//
// DSA used here:
//   LinkedList<Enemy*>, LinkedList<Chest>, LinkedList<FloorItem>
//        - the things that exist on the current floor (enemyAt, chestAt, ...)
//   TurnManager (min-heap)      - turns: who acts next
//   EventLog (queue)            - the last 8 messages
//   UndoHistory (stack)         - undo of the last steps
//   updateFog (BFS with queue)  - refreshFog(), see map/FogOfWar.h
//   generateDungeon (BSP tree)  - generateFloor(), see map/DungeonGenerator.h
// ============================================================================
#include <random>
#include <string>
#include <vector>
#include "../map/DungeonGenerator.h"
#include "../map/FogOfWar.h"
#include "../entities/Player.h"
#include "../items/LootTable.h"
#include "EventLog.h"
#include "Fx.h"
#include "TurnManager.h"
#include "Undo.h"

struct World {
    std::mt19937 rng;                  // the one random generator (seeded, so runs can be repeated)
    unsigned seed = 0;
    Difficulty difficulty = NORMAL;
    int floor = 1;                     // current floor, 1 to 8
    Grid grid;                         // the tile map of this floor
    Player player;
    LinkedList<Enemy*> enemies;        // enemies are allocated with new, so we store pointers
    LinkedList<Chest> chests;
    LinkedList<FloorItem> floorItems;  // loose items lying on the floor
    TurnManager turns;
    EventLog log;
    UndoHistory undo;
    bool won = false;                  // set when the floor-8 boss dies
    int nextId = 1;                    // id given to the next enemy (the player is always 0)
    std::vector<Position> debugExplored;   // last BFS an enemy ran (shown in the debug view)
    std::vector<Fx> fx;                    // recent events for the front end
    int fxSerial = 0;

    ~World() { clearFloor(); }         // free the enemies when the world is destroyed
    const DifficultyConfig& cfg() const { return difficultyConfig(difficulty); }
    bool over() const { return won || !player.alive; }

    // Score = coins + 10 per kill + 50 per floor cleared, times the difficulty multiplier.
    int score() const {
        int base = player.coins + 10 * player.kills + 50 * (floor - 1);
        return (int)(base * cfg().scoreMultiplier);
    }
    int sightRadius() const { return player.hasTorch ? 9 : 7; }

    // Record "something happened" for the front end (see Fx.h). Only the newest
    // 100 to 200 events are kept so the list cannot grow forever.
    void emit(FxType t, Position pos, Position to = { 0, 0 }, int value = 0, int extra = 0,
              int victim = -1, int attacker = -1) {
        Fx f;
        f.serial = ++fxSerial; f.type = t; f.pos = pos; f.to = to;
        f.value = value; f.extra = extra; f.victim = victim; f.attacker = attacker;
        fx.push_back(f);
        if (fx.size() > 200) fx.erase(fx.begin(), fx.begin() + 100);
    }

    // ---- Look-ups. Each one walks a linked list from head to tail: O(n) ----
    // (n is small: at most a few dozen enemies per floor, so this is fast enough.)
    Enemy* enemyAt(Position p) const {
        for (ListNode<Enemy*>* n = enemies.head; n; n = n->next)
            if (n->data->alive && n->data->pos == p) return n->data;
        return nullptr;
    }
    Chest* chestAt(Position p) const {             // closed chests only
        for (ListNode<Chest>* n = chests.head; n; n = n->next)
            if (!n->data.opened && n->data.pos == p) return &n->data;
        return nullptr;
    }
    // Can an enemy stand on this tile? (floor tile, and nobody or nothing on it)
    bool freeForEnemy(Position p) const {
        return grid.walkable(p.x, p.y) && p != player.pos && !enemyAt(p) && !chestAt(p);
    }
    // Is at least one living enemy on a tile the player can currently see?
    bool enemyInView() const {
        for (ListNode<Enemy*>* n = enemies.head; n; n = n->next)
            if (n->data->alive && grid.at(n->data->pos.x, n->data->pos.y).visible) return true;
        return false;
    }
    // Recalculate which tiles the player can see (BFS limited to the sight radius).
    void refreshFog() { updateFog(grid, player.pos, sightRadius()); }

    // Throw away everything that belongs to the current floor.
    void clearFloor() {
        turns.reset();
        for (ListNode<Enemy*>* n = enemies.head; n; n = n->next) delete n->data;   // we own these pointers
        enemies.clear(); chests.clear(); floorItems.clear();
        undo.clear(); debugExplored.clear();
    }

    // End-of-turn clean-up of dead enemies.
    // Order matters: the heap must forget an enemy BEFORE we delete it, otherwise
    // the heap would hold a dangling pointer.
    void removeDead() {
        turns.purgeDead();                         // 1. drop heap pointers
        enemies.removeIf([](Enemy* e) { if (e->alive) return false; delete e; return true; });   // 2. delete
    }

    // Build the current floor. The random generator is re-seeded from the run seed
    // and the floor number, so the same seed always gives the same floor.
    void generateFloor() {
        clearFloor();
        rng.seed(seed + 7919u * floor);
        DungeonPlan p = generateDungeon(floorSpec(floor), floor, cfg().enemyCount, rng);
        grid = p.grid;
        player.pos = p.start;
        nextId = 1;
        turns.add(&player, 0);                     // the player acts first
        for (const Spawn& s : p.spawns) {          // create the enemies the generator asked for
            Enemy* e = new Enemy(nextId++, s.type, s.pos, floor, cfg());
            enemies.pushBack(e);
            turns.add(e, 1000 / e->speed);         // faster enemies get an earlier first turn
        }
        for (Position c : p.chests) chests.pushBack({ c, false });
        for (const FloorItem& f : p.loose) floorItems.pushBack(f);
        refreshFog();
        emit(FX_NEW_FLOOR, player.pos, player.pos, floor);
    }

    // Start a fresh run: reset the player to the starting values and build floor 1.
    void newRun(Difficulty d, unsigned s) {
        difficulty = d; seed = s; floor = 1; won = false;
        player.inv.clear();
        player.id = 0; player.alive = true;
        player.hp = player.maxHp = cfg().startHp;
        player.attack = 4; player.defense = 0;
        player.coins = player.kills = 0;
        player.level = 1; player.xp = 0; player.turns = 0; player.regenTicks = 0;
        player.hasTorch = false;
        player.weaponId = RUSTY_SWORD; player.bowId = SHORT_BOW; player.armorId = NO_ITEM;
        player.refreshSpeed();
        player.inv.add(ARROWS, cfg().startArrows);
        player.inv.add(POTION, 1);
        log.clear();
        log.add("You enter the dungeon.");
        generateFloor();
    }
};
