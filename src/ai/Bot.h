#pragma once
// Bot.h: a simple player bot: used by tests/balance.cpp for difficulty numbers and by "dungeon --autoplay".
// It knows the whole map, fights what is next to it or in line, opens chests, rests, heals,
// equips better gear, drops junk when the pack is full, then takes the stairs.
// The bot plays by calling the same Actions functions as a human player, so it cannot cheat the rules.
// botStep() decides ONE action per call using a fixed priority list (first rule that applies wins).
// DSA: BFS using Queue. bfsDistances picks the nearest goal and bfsSearch gives the next step towards it.
// DSA: singly linked list traversal over w.floorItems and w.chests (LinkedList nodes) to look for goals.
#include "../Game.h"

// Index of the first inventory slot whose item satisfies pred, or -1 if there is none.
// pred is a plain function pointer (e.g. isHeal). Linear search, O(number of slots).
inline int slotOf(const World& w, bool (*pred)(const ItemInfo&)) {
    for (int i = 0; i < w.player.inv.slots(); i++)
        if (pred(*items().find(w.player.inv.slot(i).itemId))) return i;
    return -1;
}
// A "heal" item is any consumable item.
inline bool isHeal(const ItemInfo& i) { return i.type == CONSUMABLE; }

// Is this item an upgrade (or a plain consumable) the bot would carry?
// Weapons, armour and bows only count if they beat what the player already uses.
inline bool wanted(const World& w, int itemId) {
    const ItemInfo* i = items().find(itemId);
    switch (i->type) {
    case MELEE: return i->bonus > w.player.weaponBonus();
    case ARMOR: return i->bonus > w.player.armorBonus();
    case RANGED: return i->bonus > Player::bonusOf(w.player.bowId);
    default: return true;
    }
}

// One bot action. Returns false when it cannot do anything useful.
inline bool botStep(World& w) {
    Player& p = w.player;
    // Finish the turn so enemies move; every successful action goes through this.
    auto act = [&]() { Actions::endTurn(w); return true; };

    // 1. Badly hurt (below 45% HP): use a healing item if the pack has one. (Integer maths avoids floats.)
    if (p.hp * 100 < p.maxHp * 45) {
        int s = slotOf(w, isHeal);
        if (s >= 0 && Actions::useSlot(w, s)) return act();
    }
    // 2. Hurt (below 75%) and no enemy in view: just wait a turn, because HP regenerates while it is quiet.
    //    A rest cannot be undone, so the undo history is dropped.
    if (p.hp * 100 < p.maxHp * 75 && !w.enemyInView()) { w.undo.clear(); return act(); }   // rest while it is quiet
    // 3. Equip anything better. Consumables and ammo are skipped here (using them would waste them).
    for (int i = 0; i < p.inv.slots(); i++)
        if (wanted(w, p.inv.slot(i).itemId) && items().find(p.inv.slot(i).itemId)->type != CONSUMABLE
            && items().find(p.inv.slot(i).itemId)->type != AMMO && Actions::useSlot(w, i)) return act();
    // 4. Fight. Walking into an adjacent enemy is a melee attack.
    for (int d = 0; d < 4; d++)                                   // adjacent enemy
        if (w.enemyAt({ p.pos.x + DX[d], p.pos.y + DY[d] })) { Actions::move(w, DX[d], DY[d]); return act(); }
    // 5. Otherwise shoot if an enemy stands in a straight line within bow range and we can see that way.
    for (int d = 0; d < 4; d++)                                   // enemy in line of fire
        if (p.inv.count(ARROWS) > 0 && Combat::firstTargetInLine(w, p.pos, DX[d], DY[d], Combat::BOW_RANGE)
            && w.grid.at(p.pos.x + DX[d], p.pos.y + DY[d]).visible) { Actions::shoot(w, DX[d], DY[d]); return act(); }

    // 6. Make room when the pack is full by dropping the cheapest item we would not use anyway.
    if (p.inv.slots() >= Inventory::MAX_SLOTS) {                  // full pack: drop the least useful stack
        int worst = -1, worstValue = 1 << 30;                     // "minimum search": start with a huge value
        for (int i = 0; i < p.inv.slots(); i++) {
            const ItemInfo* info = items().find(p.inv.slot(i).itemId);
            if (info->type == CONSUMABLE || info->type == AMMO || wanted(w, info->id)) continue;
            if (info->value < worstValue) { worstValue = info->value; worst = i; }
        }
        if (worst >= 0 && Actions::dropSlot(w, worst)) return act();
    }

    // Goal: nearest wanted floor item (short walk), else nearest chest, else the stairs.
    // One BFS from the player gives the walking distance to every tile; each goal is then an O(1) lookup.
    std::vector<int> dist = bfsDistances(w.grid, p.pos);
    auto at = [&](Position q) { return dist[q.y * w.grid.w + q.x]; };
    Position goal{ -1, -1 };                                       // x < 0 means "no goal chosen yet"
    int best = 1 << 30;
    bool full = p.inv.slots() >= Inventory::MAX_SLOTS;
    // Floor items: only those within 10 steps that we want and that still fit in the pack.
    for (ListNode<FloorItem>* n = w.floorItems.head; n; n = n->next) {
        int d = at(n->data.pos);
        const ItemInfo* info = items().find(n->data.stack.itemId);
        bool fits = !full || info->type == CURRENCY || (info->maxStack > 1 && p.inv.count(info->id) > 0);
        if (d > 0 && d <= 10 && d < best && fits && wanted(w, info->id)) { best = d; goal = n->data.pos; }
    }
    // Chests: the nearest unopened one within 80 steps (d > 0 also skips unreachable tiles, which are -1).
    if (goal.x < 0)
        for (ListNode<Chest>* n = w.chests.head; n; n = n->next) {
            int d = at(n->data.pos);
            if (!n->data.opened && d > 0 && d <= 80 && d < best) { best = d; goal = n->data.pos; }
        }
    // Nothing else to do: find the stairs by scanning the whole grid, O(w * h).
    if (goal.x < 0)
        for (int y = 0; y < w.grid.h; y++) for (int x = 0; x < w.grid.w; x++)
            if (w.grid.at(x, y).type == STAIRS) goal = { x, y };
    if (goal == p.pos) {                                           // on the stairs
        Actions::descend(w); Actions::beginFloor(w); return true;
    }
    // Walk one step along a shortest path (BFS) to the goal. firstStep == our own tile means "no path".
    Position next = bfsSearch(w.grid, p.pos, goal).firstStep;
    if (next == p.pos) { w.undo.clear(); return act(); }
    Actions::move(w, next.x - p.pos.x, next.y - p.pos.y);
    return act();
}
