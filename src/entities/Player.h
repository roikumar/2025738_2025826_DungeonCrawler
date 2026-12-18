#pragma once
// Player.h: everything that belongs to the player character: stats from Entity, the
// inventory, equipped items, experience and a few counters used for score and healing.
//
// DSA: the pack is a linked list (Inventory, see items/Inventory.h). Item stats are
// looked up in the item BST through items(). World owns the single Player object.
#include "Entity.h"
#include "../items/Inventory.h"

// The player extends Entity with game-specific data.
struct Player : Entity {
    static const int BASE_SPEED = 10;    // speed with no armor penalty (same as Entity's default)
    Inventory inv;                       // the pack: linked list of item stacks
    int coins = 0, kills = 0;            // coins are the main part of the score
    int level = 1, xp = 0;               // xp counts towards the next level (see Combat::gainXp)
    int turns = 0, regenTicks = 0;       // turns taken; quiet turns counted towards 1 HP of regeneration
    int weaponId = NO_ITEM, bowId = NO_ITEM, armorId = NO_ITEM;    // equipped items (NO_ITEM = none)
    bool hasTorch = false;               // a torch gives a larger sight radius (World::sightRadius)

    // XP needed to leave level lvl: 20 for level 1, then 12 more for each level after.
    static int xpFor(int lvl) { return 20 + 12 * (lvl - 1); }        // xp needed to leave this level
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
