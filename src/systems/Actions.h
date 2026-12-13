#pragma once
// ============================================================================
// Actions.h - Module M6: what the player can DO
//
// One function per player action (move, descend, ...). Each returns true if the
// action used up the player's turn. The caller (Game.h) then calls endTurn(),
// which lets every enemy act.
// ============================================================================
#include <string>
#include "World.h"

namespace Actions {



// Move one tile.
// Returns false (no turn used) only when the way is blocked by a wall.
inline bool move(World& w, int dx, int dy) {
    Position p{ w.player.pos.x + dx, w.player.pos.y + dy };
    if (!w.grid.walkable(p.x, p.y)) return false;  // wall: nothing happens, no turn used
    w.player.pos = p;
    return true;
}


// Go down the stairs. Returns false: the turn is not used, because the whole floor changes.
inline bool descend(World& w) {
    if (w.grid.at(w.player.pos.x, w.player.pos.y).type != STAIRS) {
        return false;
    }
    if (w.floor >= FINAL_FLOOR) return false;      // the last floor has no way down yet
    w.floor++;
    w.generateFloor();                             // new heap: the player acts first
    return false;
}





}  // namespace Actions
