#pragma once
// ============================================================================
// Actions.h - Module M6: what the player can DO
//
// One function per player action (move, shoot, descend, use an item, ...).
// Each function returns true if the action used up the player's turn. The
// caller (Game.h) then calls endTurn(), which lets every enemy act.
//
// DSA used here:
//   Stack (UndoHistory)  - move() pushes a snapshot, undoMove() pops it
//   Min-heap (TurnManager) - endTurn() asks the heap who acts next
//   LinkedList           - pickUp() walks and edits the list of floor items
// ============================================================================
#include <string>
#include "Combat.h"

namespace Actions {

const int REGEN_EVERY = 8;                         // quiet turns per HP regained

// Pick up everything lying on the player's tile.
// Items that do not fit into the pack stay on the floor (give() returns what is left).
inline void pickUp(World& w) {
    bool took = false;
    w.floorItems.removeIf([&](FloorItem& f) {      // removeIf walks the list and deletes the matching nodes
        if (f.pos != w.player.pos) return false;
        took = true;
        f.stack.qty = Combat::give(w, f.stack);    // quantity left over after the pack took what it could
        return f.stack.qty == 0;                   // remove the floor item only if everything was taken
    });
    if (took) w.undo.clear();                      // undo must not lose pickups
}

// Move one tile, OR attack an enemy there, OR open a chest there.
// Returns false (no turn used) only when the way is blocked by a wall.
inline bool move(World& w, int dx, int dy) {
    Position p{ w.player.pos.x + dx, w.player.pos.y + dy };
    if (Enemy* e = w.enemyAt(p)) {                 // bumping into an enemy = melee attack
        w.undo.clear();
        Combat::playerHits(w, *e, w.player.weaponBonus(), false);
        return true;
    }
    if (Chest* c = w.chestAt(p)) { w.undo.clear(); Combat::openChest(w, *c); return true; }
    if (!w.grid.walkable(p.x, p.y)) return false;  // wall: nothing happens, no turn used
    // Save the state BEFORE moving so that undo can restore it (stack push, O(1)).
    w.undo.push({ w.player.pos, w.player.hp, w.player.inv.count(ARROWS), w.player.coins });
    w.player.pos = p;
    pickUp(w);
    if (w.grid.at(p.x, p.y).type == STAIRS) w.log.add("Stairs down. Press E or > to descend.");
    return true;
}

// Shoot the first enemy in a straight line (up, down, left or right).
inline bool shoot(World& w, int dx, int dy) {
    if (w.player.bowId == NO_ITEM) { w.log.add("You have no bow equipped."); return false; }
    if (w.player.inv.count(ARROWS) < 1) { w.log.add("You have no arrows.", LOG_BAD); return false; }
    Enemy* e = Combat::firstTargetInLine(w, w.player.pos, dx, dy, Combat::BOW_RANGE);
    if (!e) { w.log.add("No target in range that way."); return false; }
    w.player.inv.remove(ARROWS, 1);
    w.undo.clear();
    w.emit(FX_SHOT, w.player.pos, e->pos);
    Position where = e->pos;
    Combat::playerHits(w, *e, Player::bonusOf(w.player.bowId), true);
    if (randInt(w.rng, 100) < Combat::ARROW_RECOVERY_PERCENT)      // sometimes the arrow survives
        w.floorItems.pushBack({ where, { ARROWS, 1 } });
    return true;
}

// Go down the stairs. Returns false: the turn is not used, because the whole floor changes.
inline bool descend(World& w) {
    if (w.grid.at(w.player.pos.x, w.player.pos.y).type != STAIRS) {
        w.log.add("There are no stairs here.");
        return false;
    }
    if (w.floor >= FINAL_FLOOR) { Combat::victory(w); return false; }   // stairs on the last floor end the game
    w.floor++;
    w.player.hp = std::min(w.player.maxHp, w.player.hp + w.player.maxHp / 4);   // a quarter heal as a reward
    w.log.add("You descend to floor " + std::to_string(w.floor) + ".", LOG_SPECIAL);
    w.generateFloor();                             // new heap: the player acts first
    return false;
}

// Uses or equips the item in an inventory slot.
inline bool useSlot(World& w, int slot) {
    if (slot < 0 || slot >= w.player.inv.slots()) return false;
    int id = w.player.inv.slot(slot).itemId;
    const ItemInfo* info = items().find(id);       // item database lookup (BST, O(log n))
    if (info->type == CONSUMABLE) {                // food or potion: heal
        if (w.player.hp >= w.player.maxHp) { w.log.add("You are already at full HP."); return false; }
        int heal = (int)(info->bonus * w.cfg().healStrength + 0.5f);   // difficulty changes the healing power
        int before = w.player.hp;
        w.player.hp = std::min(w.player.maxHp, w.player.hp + heal);
        w.player.inv.remove(id, 1);
        w.log.add(std::string(id == POTION ? "You drink a " : "You eat ") + info->name + " (+" + std::to_string(w.player.hp - before) + " HP).", LOG_GOOD);
        w.emit(FX_HEAL, w.player.pos, w.player.pos, w.player.hp - before);
    } else if (info->type == MELEE || info->type == ARMOR || info->type == RANGED) {   // equipment
        // "equipped" is a reference to the right slot (weapon, armor or bow), so one
        // piece of code handles all three.
        int& equipped = info->type == MELEE ? w.player.weaponId
                      : info->type == ARMOR ? w.player.armorId : w.player.bowId;
        int old = equipped;
        w.player.inv.removeSlot(slot);
        equipped = id;
        if (old != NO_ITEM) w.player.inv.add(old, 1);     // swap with the old one
        w.player.refreshSpeed();                          // heavy armor makes the player slower
        w.log.add("You equip " + info->name + ".", LOG_GOOD);
        w.emit(FX_EQUIP, w.player.pos, w.player.pos, 0, id);
    } else {
        w.log.add("Press F and a direction to shoot arrows.");
        return false;
    }
    w.undo.clear();
    return true;
}

// Puts a whole stack on the floor under the player (to make room in a full pack).
inline bool dropSlot(World& w, int slot) {
    if (slot < 0 || slot >= w.player.inv.slots()) return false;
    ItemStack s = w.player.inv.slot(slot);
    w.player.inv.removeSlot(slot);
    w.floorItems.pushBack({ w.player.pos, s });
    w.log.add("You drop " + items().find(s.itemId)->name + ".");
    w.undo.clear();
    return true;
}

// Waiting also picks up whatever lies under your feet (items you could not carry earlier).
inline bool wait(World& w) {
    w.undo.clear();
    pickUp(w);
    return true;
}

// Undo the last step (stack pop, O(1)). Only allowed when no enemy is visible,
// otherwise the player could take back a move to dodge an attack.
inline bool undoMove(World& w) {
    if (w.enemyInView()) { w.log.add("Cannot undo while an enemy is in view.", LOG_BAD); return false; }
    if (w.undo.empty()) { w.log.add("Nothing to undo."); return false; }
    Snapshot s = w.undo.pop();
    w.player.pos = s.pos; w.player.hp = s.hp; w.player.coins = s.coins;
    // The snapshot stores the arrow count: add or remove arrows to match it.
    int have = w.player.inv.count(ARROWS);
    if (have > s.arrows) w.player.inv.remove(ARROWS, have - s.arrows);
    else if (have < s.arrows) w.player.inv.add(ARROWS, s.arrows - have);
    w.refreshFog();
    w.log.add("You undo your last move.");
    return false;                                  // undo is free
}

// Ends the player's turn and runs enemies until it is the player's turn again.
//
// How the turn order works: the min-heap in w.turns holds one entry per living
// entity with the time of its next action. We put the player back with a later
// time, then keep taking the entry with the smallest time. Enemies that come
// out first act; as soon as the player comes out of the heap, it is the
// player's turn again.
inline void endTurn(World& w) {
    w.player.turns++;
    w.refreshFog();
    w.removeDead();
    if (w.over()) return;
    if (w.player.hp < w.player.maxHp && !w.enemyInView()) {        // slow healing while it is quiet
        if (++w.player.regenTicks >= REGEN_EVERY) { w.player.hp++; w.player.regenTicks = 0; }
    } else w.player.regenTicks = 0;
    w.turns.reschedule(&w.player);
    while (!w.over()) {
        Entity* e = w.turns.next();                // heap pop: smallest time first
        if (!e || e == &w.player) break;           // the player is next: stop
        static_cast<Enemy*>(e)->takeTurn(w);       // only enemies are in the heap besides the player
        w.turns.reschedule(e);
    }
    w.removeDead();
    w.refreshFog();
}

// The player's first event sits in the heap; take it out before the first action.
// (Enemies that are faster may act before the player on a new floor.)
inline void beginFloor(World& w) {
    while (!w.over()) {
        Entity* e = w.turns.next();
        if (!e || e == &w.player) break;
        static_cast<Enemy*>(e)->takeTurn(w);
        w.turns.reschedule(e);
    }
}

}  // namespace Actions
