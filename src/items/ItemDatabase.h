#pragma once
// ItemDatabase.h: the list of every item in the game (name, type, value, bonus, ...).
// Other code asks it for an item by id, e.g. items().find(POTION)->name.
//
// DSA: binary search tree. The items are stored in a BST<ItemInfo> keyed by id, so
// find() is O(h) with h the tree height (about log n for this mixed insertion order;
// tests/test_game.cpp checks that the height stays below 7 for the 13 items).
// Used all over the game: Inventory sorting, Combat::give, the inventory screens, the bot.
#include "Item.h"
#include "../ds/BST.h"
// Every item definition lives in one BST keyed by id.
class ItemDatabase {
    BST<ItemInfo> tree;
public:
    // Fills the tree once, when the database is first created (see items() below).
    ItemDatabase() {
        // inserted in a mixed order so the tree does not become a chain
        // (inserting in id order would give a tree 13 levels tall, i.e. a linked list)
        // columns: id, name, type, value, bonus, maxStack, speedPenalty
        tree.insert({ SHORT_BOW,       "Short Bow",       RANGED,     15,  2,   1, 0 });
        tree.insert({ STEEL_SWORD,     "Steel Sword",     MELEE,      40,  7,   1, 0 });
        tree.insert({ LEATHER,         "Leather Armor",   ARMOR,      15,  1,   1, 0 });
        tree.insert({ RUSTY_SWORD,     "Rusty Sword",     MELEE,       5,  2,   1, 0 });
        tree.insert({ FOOD,            "Food",            CONSUMABLE,  4, 10,  20, 0 });
        tree.insert({ PLATE,           "Plate Armor",     ARMOR,      60,  5,   1, 4 });
        tree.insert({ COINS,           "Coins",           CURRENCY,    1,  0, 9999, 0 });
        tree.insert({ IRON_SWORD,      "Iron Sword",      MELEE,      20,  4,   1, 0 });
        tree.insert({ LEGENDARY_BLADE, "Legendary Blade", MELEE,     120, 12,   1, 0 });
        tree.insert({ ARROWS,          "Arrows",          AMMO,        1,  0,  99, 0 });
        tree.insert({ POTION,          "Potion",          CONSUMABLE, 12, 30,  10, 0 });
        tree.insert({ CHAINMAIL,       "Chainmail",       ARMOR,      35,  3,   1, 2 });
        tree.insert({ TORCH,           "Torch",           TOOL,       25,  2,   1, 0 });
    }
    // Returns the item with this id, or nullptr if there is no such item. O(h).
    const ItemInfo* find(int id) const { return tree.find(id); }
    // Height of the tree; only the tests use it, to check the tree is not a chain.
    int height() const { return tree.height(); }
};
// The one shared database. A function-local static is created the first time it is
// called and then reused, so there are no global-initialisation order problems.
inline const ItemDatabase& items() { static ItemDatabase db; return db; }
