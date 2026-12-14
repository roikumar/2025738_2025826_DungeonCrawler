#pragma once
// ============================================================================
// Actions.h - Module M6: what the player can DO
//
// One function per player action (move, descend, ...). Each returns true if the
// action used up the player's turn. The caller (Game.h) then calls endTurn(),
// which lets every enemy act.
//
// DSA used here:
//   Min-heap (TurnManager) - endTurn() asks the heap who acts next
// ============================================================================
#include <string>
#include "Combat.h"

namespace Actions {



// Move one tile. Bumping into an enemy attacks it
// (The tile you bump into is not entered.)
// Returns false (no turn used) only when the way is blocked by a wall.
inline bool move(World& w, int dx, int dy) {
    Position p{ w.player.pos.x + dx, w.player.pos.y + dy };
    if (Enemy* e = w.enemyAt(p)) {                 // bumping into an enemy = melee attack
        Combat::playerHits(w, *e, w.player.weaponBonus(), false);
        return true;
    }
    if (!w.grid.walkable(p.x, p.y)) return false;  // wall: nothing happens, no turn used
    w.player.pos = p;
    if (w.grid.at(p.x, p.y).type == STAIRS) w.log.add("Stairs down. Press E or > to descend.");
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




// Ends the player's turn and runs enemies until it is the player's turn again.
//
// How the turn order works: the min-heap in w.turns holds one entry per living
// entity with the time of its next action. We put the player back with a later
// time, then keep taking the entry with the smallest time. Enemies that come
// out first act; as soon as the player comes out of the heap, it is the
// player's turn again.
inline void endTurn(World& w) {
    w.refreshFog();
    w.removeDead();
    if (w.over()) return;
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
