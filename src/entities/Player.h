#pragma once
// Player.h: everything that belongs to the player character on top of the stats it
// gets from Entity. World owns the single Player object.
#include "Entity.h"

// The player extends Entity with game-specific data.
struct Player : Entity {
    static const int BASE_SPEED = 10;    // speed with no armor penalty (same as Entity's default)
    int coins = 0, kills = 0;            // coins are the main part of the score

    int weaponBonus() const { return 0; }     // no items yet
    int armorBonus() const { return 0; }
};
