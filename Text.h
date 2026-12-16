#pragma once
#include <string>
#include <vector>
#include "../Game.h"

// ============================================================================
// Text.h - screen text shared by both front ends (no SFML in this file)
//
// The window version draws these lines with sf::Text. The console version prints them directly.
// DSA: walks the linked list of floor items in glyphAt and the inventory list in screenLines.
//      The leaderboard screen reads the AVL tree through board.top().
// ============================================================================

// Text lines for every screen that is not the dungeon itself (menu, pause, inventory, ...).
// The line at the cursor position starts with "> ".
inline std::vector<std::string> screenLines(const Game& g) {
    std::vector<std::string> v;
    // "option" adds one menu line and marks it if the cursor is on it.
    auto option = [&](int i, const std::string& s) { v.push_back((g.cursor == i ? "> " : "  ") + s); };
    const World& w = g.world;
    switch (g.state) {
    case MENU:
        v = { "DUNGEON CRAWLER", "" };
        option(0, "New Game"); option(1, "Leaderboard"); option(2, "Quit");
        break;
    case DIFFICULTY:
        v = { "CHOOSE DIFFICULTY", "" };
        option(0, "Easy"); option(1, "Normal"); option(2, "Hard");
        break;
    case PAUSED:
        v = { "PAUSED", "" };
        option(0, "Resume"); option(1, "Controls"); option(2, "Abandon run");
        break;
    case INVENTORY: {
        const Player& p = w.player;
        auto name = [](int id) { const ItemInfo* i = items().find(id); return i ? i->name : std::string("none"); };
        v = {
              "INVENTORY  (Enter use/equip, X drop, 1 name, 2 value, 3 type, I close)",
              "Weapon: " + name(p.weaponId) + "   Bow: " + name(p.bowId) + "   Armor: " + name(p.armorId), "" };
        if (p.inv.slots() == 0) v.push_back("  (empty)");
        for (int i = 0; i < p.inv.slots(); i++) {
            const ItemStack& s = p.inv.slot(i);
            const ItemInfo* info = items().find(s.itemId);
            option(i, info->name + "  x" + std::to_string(s.qty) + "   value " + std::to_string(info->value)
                      + (info->bonus ? "   +" + std::to_string(info->bonus) : ""));
        }
        break;
    }
    case GAME_OVER:
        v = { w.won ? "VICTORY!" : "GAME OVER", "",
              "Floor " + std::to_string(w.floor) + "   Level " + std::to_string(w.player.level) + "   Coins " + std::to_string(w.player.coins) + "   Kills " + std::to_string(w.player.kills),
              "Final score: " + std::to_string(w.score()), "", "Press Enter" };
        break;
    case NAME_ENTRY:
        v = { "NEW HIGH SCORE: " + std::to_string(w.score()), "", "Your name: " + g.nameBuffer + "_", "", "Press Enter" };
        break;
    case LEADERBOARD: {
        v = { "TOP 10", "" };
        int rank = 1;
        for (const ScoreEntry& e : g.board.top())
            v.push_back(std::to_string(rank++) + ". " + e.name + "   " + std::to_string(e.score) + "   " + e.difficulty + "   floor " + std::to_string(e.floor));
        if (rank == 1) v.push_back("No scores yet.");
        v.push_back(""); v.push_back("Press Enter");
        break;
    }
    default: break;
    }
    return v;
}

// One status line: HP, level, floor, coins, score, arrows, weapon, difficulty.
// One status line: HP, floor, coins, score and more as the game grows.
inline std::string hudLine(const World& w) {
    const ItemInfo* weapon = items().find(w.player.weaponId);
    return "HP " + std::to_string(w.player.hp) + "/" + std::to_string(w.player.maxHp)
         + "  Lv " + std::to_string(w.player.level)
         + "  Floor " + std::to_string(w.floor) + "/" + std::to_string(FINAL_FLOOR)
         + "  Coins " + std::to_string(w.player.coins) + "  Score " + std::to_string(w.score())
         + "  Arrows " + std::to_string(w.player.inv.count(ARROWS))
         + "  " + (weapon ? weapon->name : "Fists") + "  " + difficultyName(w.difficulty);
}

// Character for tile (x, y) as the player currently knows it (console version).
// Priority: unseen tile (blank) > player > visible enemy > chest > item > terrain.
// Enemies are only shown on tiles in view: that is the fog of war.
inline char glyphAt(const World& w, int x, int y) {
    const Tile& t = w.grid.at(x, y);
    Position p{ x, y };
    if (!t.seen) return ' ';
    if (p == w.player.pos) return '@';
    if (t.visible) if (Enemy* e = w.enemyAt(p)) return e->glyph();
    if (w.chestAt(p)) return '$';
    for (ListNode<FloorItem>* n = w.floorItems.head; n; n = n->next)      // walk the linked list of loose items
        if (n->data.pos == p) return n->data.stack.itemId == COINS ? '*' : n->data.stack.itemId == ARROWS ? '/' : '!';
    return t.type == WALL ? '#' : t.type == STAIRS ? '>' : '.';
}

// Readable name of an item category.
inline const char* itemTypeName(ItemType t) {
    switch (t) {
    case CURRENCY: return "Currency"; case MELEE: return "Melee weapon"; case RANGED: return "Bow";
    case AMMO: return "Ammunition"; case CONSUMABLE: return "Consumable"; case ARMOR: return "Armor";
    default: return "Tool";
    }
}
// "Melee weapon  +7 attack"
inline std::string itemSummary(const ItemInfo& i) {
    std::string s = itemTypeName(i.type);
    if (i.type == MELEE || i.type == RANGED) s += "  +" + std::to_string(i.bonus) + " attack";
    else if (i.type == ARMOR) s += "  +" + std::to_string(i.bonus) + " defense" + (i.speedPenalty ? "  -" + std::to_string(i.speedPenalty) + " speed" : "");
    else if (i.type == CONSUMABLE) s += "  heals " + std::to_string(i.bonus) + " HP";
    return s;
}

// The controls list shown by H (and by "Controls" in the pause menu).
inline std::vector<std::string> helpLines() {
    return { "CONTROLS", "",
             "Arrows / WASD   move, bump to attack or open chests",
             "F + direction   shoot an arrow (6 tiles, needs a bow)",
             "I               inventory (Enter use/equip, X drop, 1 2 3 sort)",
             "E or >          take the stairs",
             "U               undo your last step (no enemy in view)",
             "Space           wait one turn (also picks up items under you)",
             "F1              debug view (BFS tiles, turn heap)",
             "F12             screenshot",
             "Esc             pause", "",
             "Find the stairs on each floor. Clear floor 8 to win." };
}
