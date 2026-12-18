#pragma once
// ============================================================================
// Fx.h - "effects" events (things that just happened)
//
// The game rules (Combat.h, Actions.h) write one of these into World::fx every
// time something visible happens: a hit, an arrow shot, a pickup, a death...
// The SFML front end reads the list and plays animations (floating numbers,
// arrows in flight, screen shake). The rules never read this list back, so the
// console version and the tests work without any graphics.
// ============================================================================
#include "../map/Grid.h"

enum FxType {
    FX_PLAYER_HIT,    // pos = player, to = attacker, value = damage, extra = 1 if ranged
    FX_ENEMY_HIT,     // pos = enemy,  to = attacker, value = damage, extra = 1 if ranged
    FX_SHOT,          // arrow flies pos -> to (fired by the player)
    FX_ENEMY_SHOT,    // arrow flies pos -> to (fired by an archer)
    FX_DEATH,         // pos = where it died, extra = EnemyType
    FX_HEAL,          // value = HP restored
    FX_PICKUP,        // value = quantity, extra = item id
    FX_LEVEL_UP,
    FX_CHEST,         // pos = chest
    FX_ALERT,         // an enemy noticed the player
    FX_NEW_FLOOR,
    FX_EQUIP
};

struct Fx {
    int serial = 0;           // 1, 2, 3 ... so a front end can remember what it has already shown
    FxType type = FX_ALERT;
    Position pos{ 0, 0 }, to{ 0, 0 };   // where it happened, and where it came from / went to
    int value = 0, extra = 0;           // meaning depends on the type (see the list above)
    int victim = -1, attacker = -1;     // entity ids (the player is 0)
};
