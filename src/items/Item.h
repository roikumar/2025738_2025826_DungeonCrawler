#pragma once
// Item.h: the plain data types that describe items. There is no logic here;
// the item list itself is in ItemDatabase.h and the player's pack is in Inventory.h.
#include <string>

// What kind of thing an item is. The game checks this to decide what "use" means
// (equip a weapon, wear armor, drink a potion, ...) and Inventory sorts by it.
enum ItemType { CURRENCY, MELEE, RANGED, AMMO, CONSUMABLE, ARMOR, TOOL };

// Unique number for every item. It is the key of the item BST in ItemDatabase.h.
// The values are spaced out by kind (1x = swords, 2x = bow gear, ...) only for readability.
// NO_ITEM (0) means "nothing", for example an empty equipment slot.
enum ItemId {
    NO_ITEM = 0, COINS = 1,
    RUSTY_SWORD = 10, IRON_SWORD = 11, STEEL_SWORD = 12, LEGENDARY_BLADE = 13,
    SHORT_BOW = 20, ARROWS = 21,
    FOOD = 30, POTION = 31,
    LEATHER = 40, CHAINMAIL = 41, PLATE = 42,
    TORCH = 50
};

// The fixed definition of one kind of item (what the BST stores).
// id:           the ItemId; BST<ItemInfo> needs this member to order its nodes
// name:         text shown in the inventory
// type:         see ItemType
// value:        worth in coins; shown to the player and used by "sort by value"
// bonus:        attack (weapons), defense (armor), HP healed (consumables)
// maxStack:     how many fit in one inventory slot (1 = never stacks)
// speedPenalty: subtracted from the player's speed while wearing it (heavy armor is slower)
struct ItemInfo { int id; std::string name; ItemType type; int value, bonus, maxStack, speedPenalty; };

// A pile of identical items in one inventory slot, for example 7 arrows.
struct ItemStack { int itemId; int qty; };
