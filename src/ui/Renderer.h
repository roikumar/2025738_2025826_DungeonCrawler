#pragma once
// ============================================================================
// Renderer.h - Module M14: draws the game with SFML 3 (simple version: coloured blocks)
//
// The Renderer only READS the Game/World and draws it; it never changes the game
// rules. Draw order of one frame, back to front:
//   1. clear the window
//   2. the dungeon tiles (walls, floor, stairs) with fog of war
//   3. everything standing on the map: the player, enemies, chests and items
//      (as far as this version of the game has them)
//   4. the HUD line and the message log
//   5. an overlay for the current screen (menu, game over, ...)
//   6. window.display(): shows the finished picture (double buffering)
//
// SFML ideas used here:
//   sf::RenderWindow   - the window; window.draw(x) paints x into a hidden back buffer
//   sf::RectangleShape - a coloured box. Every tile and character is one box.
//   sf::Font + sf::Text- text on the screen
// DSA: the drawing code walks the game's data structures: the linked list of enemies
//      and the message queue (log).
// ============================================================================
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "Assets.h"
#include "Text.h"
#include "../Game.h"

class Renderer {
    sf::RenderWindow& window;
    Assets assets;
    sf::RectangleShape box;              // one shared box, reused for every rectangle we draw
    std::string shotPath;                // set by requestScreenshot(); handled at the end of draw()
    static const int TILE = 20;          // one map tile is 20 x 20 pixels on screen

    // Draw a filled rectangle at pixel position (x, y).
    void fill(float x, float y, float w, float h, sf::Color c) {
        box.setPosition({ x, y });
        box.setSize({ w, h });
        box.setFillColor(c);
        window.draw(box);
    }
    // Draw one line of text. SFML 3: sf::Text is created with its font and string.
    void text(const std::string& s, float x, float y, unsigned size, sf::Color c = sf::Color(230, 230, 230)) {
        sf::Text t(assets.font, s, size);
        t.setPosition({ x, y });
        t.setFillColor(c);
        window.draw(t);
    }
    // Darken a colour: factor 1.0 = unchanged, 0.35 = dim (used for remembered tiles in the fog).
    static sf::Color shade(sf::Color c, float f) {
        return sf::Color((std::uint8_t)(c.r * f), (std::uint8_t)(c.g * f), (std::uint8_t)(c.b * f));
    }

    // The dungeon tiles. The camera follows the player but never shows past the map edge.
    // Unseen tiles stay black; seen tiles outside the player's view are drawn dim (fog of war).
    void drawTiles(const World& w, float camX, float camY) {
        const Grid& grid = w.grid;
        sf::Vector2u size = window.getSize();
        int x0 = std::max(0, (int)(camX / TILE)), y0 = std::max(0, (int)(camY / TILE));
        int x1 = std::min(grid.w, (int)((camX + size.x) / TILE) + 1), y1 = std::min(grid.h, (int)((camY + size.y) / TILE) + 1);
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                const Tile& t = grid.at(x, y);
                if (!t.seen) continue;
                sf::Color c = t.type == WALL ? sf::Color(70, 70, 100) : t.type == STAIRS ? sf::Color(235, 200, 60) : sf::Color(120, 105, 95);
                fill(x * TILE - camX, y * TILE - camY, TILE - 1, TILE - 1, t.visible ? c : shade(c, 0.35f));
            }
    }
    // A small square inside a tile (characters and items).
    void drawBlock(Position p, float camX, float camY, int inset, sf::Color c) {
        fill(p.x * TILE - camX + inset, p.y * TILE - camY + inset, TILE - 1 - 2 * inset, TILE - 1 - 2 * inset, c);
    }

    // Colour of each enemy type.
    static sf::Color enemyColor(EnemyType t) {
        return t == GOBLIN ? sf::Color(90, 200, 90) : t == ARCHER ? sf::Color(200, 200, 230)
             : t == ORC ? sf::Color(200, 100, 60) : sf::Color(180, 70, 210);
    }

    // Everything that stands on the map.
    void drawObjects(const World& w, float camX, float camY) {
        for (ListNode<Chest>* n = w.chests.head; n; n = n->next)                 // linked list of chests
            if (w.grid.at(n->data.pos.x, n->data.pos.y).seen)
                drawBlock(n->data.pos, camX, camY, 3, n->data.opened ? sf::Color(110, 90, 40) : sf::Color(230, 175, 50));
        for (ListNode<FloorItem>* n = w.floorItems.head; n; n = n->next) {       // linked list of loose items
            if (!w.grid.at(n->data.pos.x, n->data.pos.y).seen) continue;
            int id = n->data.stack.itemId;
            drawBlock(n->data.pos, camX, camY, 6, id == COINS ? sf::Color(255, 225, 70) : id == ARROWS ? sf::Color(190, 190, 190) : sf::Color(235, 90, 235));
        }
        for (ListNode<Enemy*>* n = w.enemies.head; n; n = n->next) {             // linked list of enemies
            const Enemy& e = *n->data;
            if (!e.alive || !w.grid.at(e.pos.x, e.pos.y).visible) continue;      // only enemies in view
            drawBlock(e.pos, camX, camY, 3, enemyColor(e.type));
            float frac = e.maxHp > 0 ? (float)e.hp / e.maxHp : 0;                // small health bar above the enemy
            fill(e.pos.x * TILE - camX, e.pos.y * TILE - camY - 4, TILE - 1, 3, sf::Color(60, 0, 0));
            fill(e.pos.x * TILE - camX, e.pos.y * TILE - camY - 4, (TILE - 1) * frac, 3, sf::Color(220, 40, 40));
        }
        drawBlock(w.player.pos, camX, camY, 2, sf::Color(70, 140, 255));          // the player
    }

    // F1 debug view: tiles the last enemy BFS looked at, tinted blue.
    void drawDebug(const World& w, float camX, float camY) {
        for (const Position& p : w.debugExplored)
            fill(p.x * TILE - camX, p.y * TILE - camY, TILE - 1, TILE - 1, sf::Color(60, 120, 255, 90));
        std::string heap = "turn heap:";
        for (const TurnEvent& e : w.turns.queue().contents()) heap += " (" + std::to_string(e.time) + ",#" + std::to_string(e.id) + ")";
        text(heap, 8, 30, 14, sf::Color(120, 200, 255));
    }

    // The message log: the last lines, oldest first, in the bottom left corner.
    void drawLog(const World& w) {
        float y = window.getSize().y - 8.f - 20.f * w.log.size();
        for (int i = 0; i < w.log.size(); i++, y += 20.f) {
            LogKind k = w.log.kindAt(i);
            sf::Color c = k == LOG_GOOD ? sf::Color(120, 230, 120) : k == LOG_BAD ? sf::Color(240, 100, 100)
                        : k == LOG_LOOT ? sf::Color(240, 200, 90) : k == LOG_SPECIAL ? sf::Color(200, 150, 255) : sf::Color(200, 200, 200);
            text(w.log.at(i), 10, y, 16, c);
        }
    }

    // A text screen in the middle of the window (menu, game over, inventory ...).
    // The lines come from screenLines() in Text.h; the line starting with "> " is the cursor.
    void drawOverlay(const std::vector<std::string>& lines, bool darkBackground) {
        sf::Vector2u size = window.getSize();
        float h = 40.f + 28.f * lines.size(), w = 760.f;
        // make the box wider if one of the lines would stick out of it
        for (size_t i = 0; i < lines.size(); i++) {
            sf::Text t(assets.font, lines[i], i == 0 ? 24 : 18);
            w = std::max(w, t.getLocalBounds().size.x + 48.f);
        }
        w = std::min(w, (float)size.x);
        float x = (size.x - w) / 2, y = (size.y - h) / 2;
        if (darkBackground) fill(x, y, w, h, sf::Color(10, 8, 24, 235));
        for (size_t i = 0; i < lines.size(); i++) {
            bool selected = lines[i].rfind("> ", 0) == 0;
            text(lines[i], x + 24, y + 20 + 28.f * i, i == 0 ? 24 : 18, selected ? sf::Color(255, 220, 90) : sf::Color(230, 230, 230));
        }
    }

public:
    explicit Renderer(sf::RenderWindow& w) : window(w) {}

    // Loads the font. Returns false (and an error text) if the assets folder cannot be found.
    bool init(const std::string& exeDir, std::string& error) { return assets.load(exeDir, error); }

    // Ask for a screenshot of the next frame (F12).
    void requestScreenshot(const std::string& path) { shotPath = path; }

    // Called once per frame by main.cpp: draws the screen that matches the current game state.
    void draw(const Game& g, float /*dt*/) {
        const World& w = g.world;
        window.clear(sf::Color(8, 6, 14));                           // 1. clear the back buffer
        sf::Vector2u size = window.getSize();
        bool fullScreenMenu = g.state == MENU || g.state == DIFFICULTY;
        fullScreenMenu = fullScreenMenu || g.state == LEADERBOARD || g.state == NAME_ENTRY;
        bool showWorld = g.state != QUIT && !fullScreenMenu;
        if (showWorld) {
            // Camera: the pixel position of the top left corner of the view, centred on the player.
            float mapW = (float)(w.grid.w * TILE), mapH = (float)(w.grid.h * TILE);
            float camX = std::max(0.f, std::min(w.player.pos.x * TILE - size.x / 2.f, mapW - size.x));
            float camY = std::max(0.f, std::min(w.player.pos.y * TILE - size.y / 2.f, mapH - size.y));
            drawTiles(w, camX, camY);                                // 2. tiles
            if (g.debug) drawDebug(w, camX, camY);
            drawObjects(w, camX, camY);                              // 3. things on the map
            // HUD line
            text(hudLine(w), 8, 4, 16);                              // 4. HUD
            drawLog(w);
        }
        // 5. overlays: every screen that is not plain exploring
        if (g.showHelp) drawOverlay(helpLines(), true);
        else
        if (g.state != PLAYING && g.state != QUIT) drawOverlay(screenLines(g), true);

        if (!shotPath.empty()) {                       // capture the finished frame before it is shown
            sf::Texture t;
            if (t.resize(window.getSize())) {
                t.update(window);
                if (!t.copyToImage().saveToFile(shotPath)) std::fprintf(stderr, "could not save %s\n", shotPath.c_str());
            }
            shotPath.clear();
        }
        window.display();                                            // 6. show it
    }
};
