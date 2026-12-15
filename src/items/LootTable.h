#pragma once
// LootTable.h: decides what treasure chests and dead enemies give.
// Loot is made in two random steps, both using the game's single random generator:
//   1. rollLoot() picks a loot category (coins, food, armor, ...) by weighted chance.
//   2. lootToItem() turns that category into a real item stack with a quantity.
// buildLootTable() sets the weights for the current floor and difficulty.
// Used by Combat::openChest() and Combat::dropLoot() in systems/Combat.h.
//
// DSA: weighted random choice over a plain array (one linear scan, O(n) for n = 7 entries).
#include <random>
#include "Item.h"
#include "../systems/Difficulty.h"
#include "../map/BSPTree.h"        // for randInt()

// One row of the table: a category number and its weight (bigger weight = more likely).
// Note: despite its name, itemId holds a LootKind here (0..6), not an ItemId.
struct LootEntry { int itemId; int weight; };

// Picks one row at random, with chance proportional to its weight, and returns its itemId.
// Example: weights 40, 20, 10 (total 70). A roll r in 0..69 falls into the first row
// if r < 40, into the second if 40 <= r < 60, and into the third otherwise.
inline int rollLoot(const LootEntry* t, int n, std::mt19937& rng) {
    int total = 0;
    for (int i = 0; i < n; i++) total += t[i].weight;
    int r = randInt(rng, total);                  // 0 .. total-1
    for (int i = 0; i < n; i++) {
        if (r < t[i].weight) return t[i].itemId;  // r landed inside this row's share
        r -= t[i].weight;                         // otherwise skip past this row
    }
    return t[n - 1].itemId;                       // never reached while weights are positive
}

// Table categories; resolved to a concrete item by lootToItem().
// LOOT_KINDS is not a category: it is the count, used as the table size.
enum LootKind { L_COINS, L_ARROWS, L_FOOD, L_POTION, L_ARMOR, L_SWORD, L_RARE, LOOT_KINDS };

// Fills t (an array of LOOT_KINDS entries) with the weights for this floor.
// Deeper floors raise armor and swords; Hard lowers food and potions.
// Weights are multiplied by 10 so the percentage changes stay whole numbers.
inline void buildLootTable(LootEntry* t, int floor, Difficulty d) {
    const int base[LOOT_KINDS] = { 40, 20, 15, 10, 8, 5, 2 };    // percent chance on floor 1
    for (int i = 0; i < LOOT_KINDS; i++) t[i] = { i, base[i] * 10 };
    t[L_ARMOR].weight += (floor - 1) * 8;      // +8 weight per floor (the base armor weight is 80)
    t[L_SWORD].weight += (floor - 1) * 5;
    if (d == HARD) { t[L_FOOD].weight = 100; t[L_POTION].weight = 60; }    // 150 -> 100 and 100 -> 60
}

// Turns a loot category into a concrete stack. Quantities and item tiers grow with the
// floor number, so deeper floors give more coins and better gear.
inline ItemStack lootToItem(int kind, int floor, std::mt19937& rng) {
    switch (kind) {
    case L_COINS:  return { COINS, 5 + randInt(rng, 11) + 2 * floor };    // 5..15 plus 2 per floor
    case L_ARROWS: return { ARROWS, 3 + randInt(rng, 5) };                // 3..7 arrows
    case L_FOOD:   return { FOOD, 1 };
    case L_POTION: return { POTION, 1 };
    case L_ARMOR: {
        // random 0..5 plus the floor: leather below 7, chainmail from 7, plate from 11
        int r = randInt(rng, 6) + floor;
        return { r >= 11 ? PLATE : r >= 7 ? CHAINMAIL : LEATHER, 1 };
    }
    case L_SWORD:  return { floor + randInt(rng, 4) >= 6 ? STEEL_SWORD : IRON_SWORD, 1 };    // steel needs a deeper floor
    default:       return { randInt(rng, 2) ? LEGENDARY_BLADE : TORCH, 1 };                   // L_RARE: 50/50
    }
}
