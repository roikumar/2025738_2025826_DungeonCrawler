#pragma once
// Player.h: everything that belongs to the player character on top of the stats it
// gets from Entity. World owns the single Player object.
//
// DSA: the pack is a linked list (Inventory, see items/Inventory.h). Item stats are
// looked up in the item BST through items().
#include "Entity.h"
#include "../items/Inventory.h"

// The player extends Entity with game-specific data.
struct Player : Entity {
    static const int BASE_SPEED = 10;    // speed with no armor penalty (same as Entity's default)
    Inventory inv;                       // the pack: linked list of item stacks
    int coins = 0, kills = 0;            // coins are the main part of the score
    int weaponId = NO_ITEM, bowId = NO_ITEM, armorId = NO_ITEM;    // equipped items (NO_ITEM = none)
    bool hasTorch = false;               // a torch gives a larger sight radius (World::sightRadius)

    // Bonus of an item (attack, defense...) or 0 for NO_ITEM / unknown ids. One BST lookup.
    static int bonusOf(int itemId) { const ItemInfo* i = items().find(itemId); return i ? i->bonus : 0; }
    int weaponBonus() const { return bonusOf(weaponId); }     // extra attack from the equipped sword
    int armorBonus() const { return bonusOf(armorId); }       // extra defense from the equipped armor
    // Recomputes speed from the worn armor: heavy armor makes the player act less often.
    // Call after changing armorId.
    void refreshSpeed() {
        const ItemInfo* a = items().find(armorId);
        speed = BASE_SPEED - (a ? a->speedPenalty : 0);
    }
};
