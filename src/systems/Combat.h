#pragma once
// ============================================================================
// Combat.h - Modules M4 (enemy behaviour), M6 (combat) and M8 (loot drops)
//
// Part 1 (namespace Combat): damage, giving items, chests, XP, melee and ranged hits.
// Part 2 (Enemy:: functions): what an enemy does on its turn, as a finite state machine.
//
// DSA used here:
//   BFS (bfsSearch in ai/Pathfinding.h) - a chasing enemy finds the shortest path to the player
//   LinkedList                          - enemies, chests and floor items are searched and edited
//   Item database (BST)                 - items().find() in give()
// ============================================================================
#include <algorithm>
#include <string>
#include "World.h"
#include "../ai/Pathfinding.h"

namespace Combat {

const int BOW_RANGE = 6;                   // how far the player's arrows fly
const int ARCHER_RANGE = 5;                // how far a skeleton archer can shoot
const int ARROW_RECOVERY_PERCENT = 40;     // chance that a shot arrow can be picked up again

// Damage formula: attack (+ weapon) minus defense (+ armor), but never less than 1,
// so a fight can always be won.
inline int damage(int atk, int weaponBonus, int def, int armorBonus) {
    return std::max(1, atk + weaponBonus - def - armorBonus);
}

// Gives an item to the player; whatever does not fit is returned.
// Coins and torches are special: they never take an inventory slot.
inline int give(World& w, ItemStack s) {
    const ItemInfo* info = items().find(s.itemId);     // item database lookup (BST)
    if (s.itemId == COINS) {
        w.player.coins += s.qty;
        w.log.add("You found " + std::to_string(s.qty) + " coins.", LOG_LOOT);
        w.emit(FX_PICKUP, w.player.pos, w.player.pos, s.qty, COINS);
        return 0;
    }
    if (s.itemId == TORCH) {
        w.player.hasTorch = true;                      // a torch is used immediately: bigger sight radius
        w.log.add("You light a Torch. You can see farther.", LOG_LOOT);
        w.emit(FX_PICKUP, w.player.pos, w.player.pos, 1, TORCH);
        return 0;
    }
    int left = w.player.inv.add(s.itemId, s.qty);      // left = how many did NOT fit
    if (left < s.qty) {
        w.log.add("You got " + info->name + (s.qty - left > 1 ? " x" + std::to_string(s.qty - left) : "") + ".", LOG_LOOT);
        w.emit(FX_PICKUP, w.player.pos, w.player.pos, s.qty - left, s.itemId);
    }
    if (left > 0) w.log.add("Inventory full: " + info->name + " stays on the floor.", LOG_BAD);
    return left;
}

// Open a chest: roll 1 to 3 random items from the loot table.
inline void openChest(World& w, Chest& c) {
    if (c.opened) return;
    c.opened = true;
    w.log.add("You open a chest.", LOG_LOOT);
    w.emit(FX_CHEST, c.pos);
    LootEntry table[LOOT_KINDS];
    buildLootTable(table, w.floor, w.difficulty);      // weights depend on floor and difficulty
    int rolls = 1 + randInt(w.rng, 3);
    for (int i = 0; i < rolls; i++) {
        ItemStack s = lootToItem(rollLoot(table, LOOT_KINDS, w.rng), w.floor, w.rng);
        int left = give(w, s);
        if (left == 0) continue;
        Position spot = c.pos;                     // overflow lands beside the chest
        for (int d = 0; d < 4; d++) {
            Position q{ c.pos.x + DX[d], c.pos.y + DY[d] };
            if (w.grid.walkable(q.x, q.y) && q != w.player.pos) { spot = q; break; }
        }
        w.floorItems.pushBack({ spot, { s.itemId, left } });
    }
}

// A dead enemy may drop one item. The drop chance (50%) is scaled by the difficulty.
inline void dropLoot(World& w, const Enemy& e) {
    if (randInt(w.rng, 1000) >= (int)(500 * w.cfg().dropRate)) return;
    LootEntry table[LOOT_KINDS];
    buildLootTable(table, w.floor, w.difficulty);
    if (e.type == GOBLIN) table[L_COINS].weight *= 2;     // per-enemy flavour
    if (e.type == ARCHER) table[L_ARROWS].weight *= 3;
    if (e.type == ORC) { table[L_ARMOR].weight *= 3; table[L_SWORD].weight *= 3; }
    w.floorItems.pushBack({ e.pos, lootToItem(rollLoot(table, LOOT_KINDS, w.rng), w.floor, w.rng) });
}

// Killing the floor-8 boss (or taking the last stairs) wins the game.
inline void victory(World& w) {
    w.won = true;
    w.player.coins += 100;
    w.log.add("You conquered the dungeon! +100 coins.", LOG_SPECIAL);
}

// Experience: every level costs a little more; each one gives HP, and every third gives attack.
inline void gainXp(World& w, int amount) {
    Player& p = w.player;
    p.xp += amount;
    while (p.xp >= Player::xpFor(p.level)) {       // "while" because one big kill can give several levels
        p.xp -= Player::xpFor(p.level);
        p.level++;
        p.maxHp += 4;
        p.hp = std::min(p.maxHp, p.hp + 4 + p.maxHp / 5);
        if (p.level % 3 == 0) p.attack++;
        w.log.add("Level up! You are now level " + std::to_string(p.level) + ".", LOG_SPECIAL);
        w.emit(FX_LEVEL_UP, p.pos, p.pos, p.level);
    }
}

// The player hits an enemy (with a sword, or with an arrow when ranged is true).
inline void playerHits(World& w, Enemy& e, int weaponBonus, bool ranged) {
    if (!e.alive) return;
    int d = damage(w.player.attack, weaponBonus, e.defense, 0);
    e.hp -= d;
    w.log.add(std::string("You ") + (ranged ? "shoot" : "hit") + " the " + e.name() + " for " + std::to_string(d) + ".", LOG_GOOD);
    w.emit(FX_ENEMY_HIT, e.pos, w.player.pos, d, ranged ? 1 : 0, e.id, 0);
    if (e.hp > 0) { if (e.state == IDLE) e.state = CHASE; return; }   // survived: a hit wakes an idle enemy
    // The enemy died. It is only marked dead here; World::removeDead() deletes it
    // at the end of the turn (after taking it out of the turn heap).
    e.alive = false;
    w.player.kills++;
    w.player.coins += 2 + w.floor;                 // kill reward
    w.log.add(std::string("The ") + e.name() + " dies.", LOG_GOOD);
    w.emit(FX_DEATH, e.pos, e.pos, 0, e.type, e.id);
    gainXp(w, enemyStats(e.type).xp + w.floor);
    dropLoot(w, e);
    if (e.type == BOSS) victory(w);
}

// An enemy hits the player (melee, or a ranged shot from an archer).
inline void enemyHits(World& w, Enemy& e) {
    int d = damage(e.attack, 0, w.player.defense, w.player.armorBonus());
    bool ranged = manhattan(e.pos, w.player.pos) > 1;
    w.player.hp -= d;
    w.log.add(std::string("The ") + e.name() + (ranged ? " shoots you for " : " hits you for ") + std::to_string(d) + ".", LOG_BAD);
    if (ranged) w.emit(FX_ENEMY_SHOT, e.pos, w.player.pos, d, 0, 0, e.id);
    w.emit(FX_PLAYER_HIT, w.player.pos, e.pos, d, ranged ? 1 : 0, 0, e.id);
    if (w.player.hp <= 0) {
        w.player.hp = 0;
        w.player.alive = false;
        w.log.add("You died.", LOG_BAD);
    }
}

// First enemy hit by an arrow flying from `from` in direction (dx, dy).
// Walks tile by tile; a wall stops the arrow.
inline Enemy* firstTargetInLine(const World& w, Position from, int dx, int dy, int range) {
    for (int step = 1; step <= range; step++) {
        Position p{ from.x + dx * step, from.y + dy * step };
        if (!w.grid.walkable(p.x, p.y)) return nullptr;
        Enemy* e = w.enemyAt(p);
        if (e) return e;
    }
    return nullptr;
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
//            (Archers shoot every other turn: one turn to shoot, one to reload.)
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
        if (sees) { state = CHASE; w.emit(FX_ALERT, pos, pos, 0, 0, id); }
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
        if (type == ARCHER && dist > 1) {          // ranged shot: one turn to shoot, one to reload
            if (reload > 0) { reload--; break; }
            reload = 1;
        }
        Combat::enemyHits(w, *this);
        break;
    case FLEE:
        stepAwayFrom(w, w.player.pos);
        break;
    }
}
