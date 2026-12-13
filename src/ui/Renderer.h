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
//   6. window.display(): shows the finished picture (double buffering)
//
// SFML ideas used here:
//   sf::RenderWindow   - the window; window.draw(x) paints x into a hidden back buffer
//   sf::RectangleShape - a coloured box. Every tile and character is one box.
//   sf::Font + sf::Text- text on the screen
// ============================================================================
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "Assets.h"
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


    // Everything that stands on the map.
    void drawObjects(const World& w, float camX, float camY) {
        drawBlock(w.player.pos, camX, camY, 2, sf::Color(70, 140, 255));          // the player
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
        bool showWorld = g.state != QUIT;
        if (showWorld) {
            // Camera: the pixel position of the top left corner of the view, centred on the player.
            float mapW = (float)(w.grid.w * TILE), mapH = (float)(w.grid.h * TILE);
            float camX = std::max(0.f, std::min(w.player.pos.x * TILE - size.x / 2.f, mapW - size.x));
            float camY = std::max(0.f, std::min(w.player.pos.y * TILE - size.y / 2.f, mapH - size.y));
            drawTiles(w, camX, camY);                                // 2. tiles
            drawObjects(w, camX, camY);                              // 3. things on the map
            // HUD line
            text("Floor " + std::to_string(w.floor) + "/" + std::to_string(FINAL_FLOOR) + "   seed " + std::to_string(w.seed)
                 + "   arrows or WASD: move   E: stairs   Esc: quit", 8, 4, 16);
        }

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
