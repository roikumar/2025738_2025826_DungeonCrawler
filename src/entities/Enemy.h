#pragma once
// Enemy.h: the four enemy kinds, their base stats, and the Enemy struct.
// This header only declares the behaviour functions; their bodies are in
// systems/Combat.h because they need the complete World type.
//
// DSA: finite state machine. Enemy::takeTurn() switches on EnemyState
// (IDLE, CHASE, ATTACK, FLEE). While chasing, it finds its way with bfsSearch()
// (BFS using Queue, see ai/Pathfinding.h). Enemies live in World::enemies
// (a LinkedList<Enemy*>) and are scheduled by TurnManager (a min-heap).
#include <algorithm>
#include "Entity.h"
#include "../systems/Difficulty.h"

enum EnemyType { GOBLIN, ARCHER, ORC, BOSS };
// IDLE: wanders until it sees the player. CHASE: walks towards the player.
// ATTACK: next to the player (or an archer with a clear shot). FLEE: a wounded goblin runs away.
enum EnemyState { IDLE, CHASE, ATTACK, FLEE };
struct World;      // forward declaration: the full type is only needed in Combat.h

// Base stats of one enemy type, before floor and difficulty scaling.
// glyph is the letter used by the console version; sight is how many tiles away
// (Manhattan distance) the enemy notices the player; xp is the reward for killing it.
struct EnemyStats { const char* name; char glyph; int hp, attack, defense, speed, sight, xp; };

// Returns the stats table row for a type. The rows must stay in the same order as EnemyType,
// because the enum value is used as the array index. The table is static, so it is built once.
inline const EnemyStats& enemyStats(EnemyType t) {
    static const EnemyStats s[4] = {
        { "Goblin",          'g',  12,  4, 0, 14, 8,   6 },
        { "Skeleton Archer", 's',  18,  5, 1, 10, 9,   9 },
        { "Orc",             'O',  40,  9, 3,  6, 6,  16 },
        { "Dungeon Lord",    'B',  70, 10, 3,  8, 9, 100 },
    };
    return s[t];
}

// One enemy on the map. Inherits id, pos, hp, attack, ... from Entity.
struct Enemy : Entity {
    EnemyType type;
    EnemyState state = IDLE;     // current state of the state machine
    int sightRange;              // tiles; copied from the stats table
    int turnsUnseen = 0;         // turns since it last saw the player; a chasing enemy gives up after 8
    int reload = 0;              // archers need a turn to nock the next arrow

    // Builds an enemy from the stats table. Each floor makes it 10% stronger, and the
    // difficulty multipliers (enemyHp, enemyDamage, enemySpeed) are applied on top.
    // "+ 0.5f" before the (int) cast rounds to the nearest whole number instead of rounding down,
    // and std::max(1, ...) makes sure a stat can never drop to 0.
    Enemy(int newId, EnemyType t, Position p, int floor, const DifficultyConfig& c) : type(t) {
        const EnemyStats& s = enemyStats(t);
        float scale = 1.0f + 0.1f * floor;
        id = newId; pos = p;
        hp = maxHp = std::max(1, (int)(s.hp * scale * c.enemyHp + 0.5f));
        attack = std::max(1, (int)(s.attack * scale * c.enemyDamage + 0.5f));
        defense = s.defense;             // defense is not scaled
        speed = std::max(1, (int)(s.speed * c.enemySpeed + 0.5f));
        sightRange = s.sight;
    }
    const char* name() const { return enemyStats(type).name; }     // e.g. "Goblin"
    char glyph() const { return enemyStats(type).glyph; }          // e.g. 'g'

    // defined in systems/Combat.h, after World is complete
    bool canAttack(const World& w) const;                  // adjacent, or an archer with a clear line to the player
    void takeTurn(World& w);                               // one step of the state machine
    void moveTo(World& w, Position p);                     // step onto p if it is free
    void wanderOneStep(World& w);                          // random free neighbour tile (IDLE)
    void stepAwayFrom(World& w, Position threat);          // move to the neighbour farthest from threat (FLEE)
};
