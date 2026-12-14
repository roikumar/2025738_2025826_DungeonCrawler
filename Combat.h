#pragma once
// ============================================================================
// Combat.h - Modules M4 (enemy behaviour), M6 (combat) and M8 (loot drops)
//
// Part 1 (namespace Combat): damage and hits
// Part 2 (Enemy:: functions): what an enemy does on its turn, as a finite state machine.
//
// DSA used here:
//   BFS (bfsSearch in ai/Pathfinding.h) - a chasing enemy finds the shortest path to the player
// ============================================================================
#include <algorithm>
#include <string>
#include "World.h"
#include "../ai/Pathfinding.h"

namespace Combat {

const int ARCHER_RANGE = 5;                // how far a skeleton archer can shoot

// Damage formula: attack (+ weapon) minus defense (+ armor), but never less than 1,
// so a fight can always be won.
inline int damage(int atk, int weaponBonus, int def, int armorBonus) {
    return std::max(1, atk + weaponBonus - def - armorBonus);
}


// Killing the floor-8 boss (or taking the last stairs) wins the game.
inline void victory(World& w) {
    w.won = true;
    w.player.coins += 100;
    w.log.add("You conquered the dungeon! +100 coins.", LOG_SPECIAL);
}


// The player hits an enemy (with a sword, or with an arrow when ranged is true).
inline void playerHits(World& w, Enemy& e, int weaponBonus, bool ranged) {
    if (!e.alive) return;
    int d = damage(w.player.attack, weaponBonus, e.defense, 0);
    e.hp -= d;
    w.log.add(std::string("You ") + (ranged ? "shoot" : "hit") + " the " + e.name() + " for " + std::to_string(d) + ".", LOG_GOOD);
    if (e.hp > 0) { if (e.state == IDLE) e.state = CHASE; return; }   // survived: a hit wakes an idle enemy
    // The enemy died. It is only marked dead here; World::removeDead() deletes it
    // at the end of the turn (after taking it out of the turn heap).
    e.alive = false;
    w.player.kills++;
    w.player.coins += 2 + w.floor;                 // kill reward
    w.log.add(std::string("The ") + e.name() + " dies.", LOG_GOOD);
    if (e.type == BOSS) victory(w);
}

// An enemy hits the player (melee, or a ranged shot from an archer).
inline void enemyHits(World& w, Enemy& e) {
    int d = damage(e.attack, 0, w.player.defense, w.player.armorBonus());
    bool ranged = manhattan(e.pos, w.player.pos) > 1;
    w.player.hp -= d;
    w.log.add(std::string("The ") + e.name() + (ranged ? " shoots you for " : " hits you for ") + std::to_string(d) + ".", LOG_BAD);
    if (w.player.hp <= 0) {
        w.player.hp = 0;
        w.player.alive = false;
        w.log.add("You died.", LOG_BAD);
    }
}


// True if `from` shares a row or column with the player and nothing is in between.
// (An archer can only shoot in straight lines, like the player.)
inline bool clearShotAtPlayer(const World& w, Position from, int range) {
    Position t = w.player.pos;
    if (from.x != t.x && from.y != t.y) return false;      // not in line
    int dist = manhattan(from, t);
    if (dist == 0 || dist > range) return false;
    // (a > b) - (a < b) gives the sign: +1, 0 or -1, i.e. the direction of the shot
    int dx = (t.x > from.x) - (t.x < from.x), dy = (t.y > from.y) - (t.y < from.y);
    for (int s = 1; s < dist; s++) {
        Position p{ from.x + dx * s, from.y + dy * s };
        if (!w.grid.walkable(p.x, p.y) || w.enemyAt(p)) return false;   // wall or another enemy blocks
    }
    return true;
}

}  // namespace Combat

// ============================================================================
// Enemy behaviour (M4): a finite state machine
//
//   IDLE   - wanders randomly. Sees the player -> CHASE.
//   CHASE  - follows the BFS shortest path. Close enough to attack -> ATTACK.
//            Has not seen the player for 8 turns -> IDLE.
//   ATTACK - hits the player. If the player moves away -> CHASE.
//   FLEE   - a goblin with under 25% HP runs away; if cornered it fights back.
// ============================================================================

// Can this enemy hit the player right now? Melee: standing next to the player.
// Archers can also shoot along a clear row or column.
inline bool Enemy::canAttack(const World& w) const {
    if (manhattan(pos, w.player.pos) == 1) return true;
    return type == ARCHER && Combat::clearShotAtPlayer(w, pos, Combat::ARCHER_RANGE);
}

// Step to a tile if it is free; otherwise wait this turn.
inline void Enemy::moveTo(World& w, Position p) {
    if (p != pos && w.freeForEnemy(p)) pos = p;    // blocked: wait this turn
}

// IDLE behaviour: pick a random free neighbouring tile.
inline void Enemy::wanderOneStep(World& w) {
    Position options[4];
    int n = 0;
    for (int d = 0; d < 4; d++) {
        Position q{ pos.x + DX[d], pos.y + DY[d] };
        if (w.freeForEnemy(q)) options[n++] = q;
    }
    if (n) pos = options[randInt(w.rng, n)];
}

// FLEE behaviour: choose the neighbouring tile that is farthest from the threat.
inline void Enemy::stepAwayFrom(World& w, Position threat) {
    Position best = pos;
    for (int d = 0; d < 4; d++) {
        Position q{ pos.x + DX[d], pos.y + DY[d] };
        if (w.freeForEnemy(q) && manhattan(q, threat) > manhattan(best, threat)) best = q;
    }
    if (best == pos && manhattan(pos, threat) == 1) Combat::enemyHits(w, *this);   // cornered
    pos = best;
}

// One turn of one enemy. Called from Actions::endTurn when the heap says it is this enemy's time.
inline void Enemy::takeTurn(World& w) {
    if ((type == GOBLIN) && hp * 4 < maxHp) state = FLEE;      // below 25% HP
    int dist = manhattan(pos, w.player.pos);
    bool visible = w.grid.at(pos.x, pos.y).visible;            // is the enemy's tile in the player's view?
    bool sees = dist <= sightRange && visible;
    turnsUnseen = sees ? 0 : turnsUnseen + 1;

    // Switch between CHASE and ATTACK depending on whether an attack is possible now.
    if (state == ATTACK && !canAttack(w)) state = CHASE;
    if (state == CHASE && canAttack(w)) state = ATTACK;

    switch (state) {
    case IDLE:
        if (sees) { state = CHASE; }
        else wanderOneStep(w);
        break;
    case CHASE:
        if (turnsUnseen >= 8) { state = IDLE; break; }         // lost the player: give up
        if (dist <= 2 * sightRange) {              // performance guard: far enemies do not run a BFS
            SearchResult r = bfsSearch(w.grid, pos, w.player.pos, 500);   // BFS: shortest path, at most 500 tiles explored
            w.debugExplored = r.explored;          // kept so the debug view can draw the search
            moveTo(w, r.firstStep);                // take only the first step of the path
        }
        break;
    case ATTACK:
        Combat::enemyHits(w, *this);
        break;
    case FLEE:
        stepAwayFrom(w, w.player.pos);
        break;
    }
}
