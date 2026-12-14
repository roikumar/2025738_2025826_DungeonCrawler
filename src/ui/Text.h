#pragma once
#include <string>
#include <vector>
#include "../Game.h"

// ============================================================================
// Text.h - screen text shared by both front ends (no SFML in this file)
//
// The window version draws these lines with sf::Text. The console version prints them directly.
// ============================================================================

// Text lines for every screen that is not the dungeon itself (menu, pause, inventory, ...).
// The line at the cursor position starts with "> ".
inline std::vector<std::string> screenLines(const Game& g) {
    std::vector<std::string> v;
    // "option" adds one menu line and marks it if the cursor is on it.
    const World& w = g.world;
    switch (g.state) {
    case GAME_OVER:
        v = { w.won ? "VICTORY!" : "GAME OVER", "",
              "Floor " + std::to_string(w.floor) + "   Coins " + std::to_string(w.player.coins) + "   Kills " + std::to_string(w.player.kills),
              "Final score: " + std::to_string(w.score()), "", "Press Enter" };
        break;
    default: break;
    }
    return v;
}

// One status line: HP, level, floor, coins, score, arrows, weapon, difficulty.
// One status line: HP, floor, coins, score and more as the game grows.
inline std::string hudLine(const World& w) {
    return "HP " + std::to_string(w.player.hp) + "/" + std::to_string(w.player.maxHp)
         + "  Floor " + std::to_string(w.floor) + "/" + std::to_string(FINAL_FLOOR)
         + "  Coins " + std::to_string(w.player.coins) + "  Score " + std::to_string(w.score())
         + "  " + difficultyName(w.difficulty);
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
    return t.type == WALL ? '#' : t.type == STAIRS ? '>' : '.';
}

