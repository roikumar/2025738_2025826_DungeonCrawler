// ============================================================================
// Version 1 - foundation: an SFML window, the main loop, event handling and a
// player that walks around a small fixed map.
//
// What this file shows:
//   - sf::RenderWindow: the window we draw into
//   - the main loop: while the window is open -> handle events -> draw -> display
//   - events: closing the window, key presses
//   - a tile map stored as text rows, and collision with walls
// ============================================================================
#include <SFML/Graphics.hpp>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

const int TILE = 40;                    // size of one tile in pixels

// The map: '#' is a wall, '.' is floor, '>' marks where the stairs will be later.
const std::vector<std::string> MAP = {
    "####################",
    "#..................#",
    "#..####....####....#",
    "#..#..........#....#",
    "#..#..........#....#",
    "#..####....####....#",
    "#..................#",
    "#..........####....#",
    "#..........#..>....#",
    "####################",
};

// Can the player stand on tile (x, y)? Walls and positions outside the map are blocked.
bool isWalkable(int x, int y) {
    if (y < 0 || y >= (int)MAP.size()) return false;
    if (x < 0 || x >= (int)MAP[y].size()) return false;
    return MAP[y][x] != '#';
}

int main() {
    // Create the window with a title. The map is 20 x 10 tiles of 40 pixels (800 x 400),
    // plus 40 extra pixels at the bottom for the text line.
    sf::RenderWindow window(sf::VideoMode({ 800, 440 }), "Dungeon Crawler - Version 1");
    window.setFramerateLimit(60);               // at most 60 frames per second
    window.setKeyRepeatEnabled(false);          // holding a key moves only one step

    // Load the font from the assets folder (SFML 3 uses openFromFile).
    // The program may be started from Version1 or from Version1/build, so look in both places.
    std::string fontPath = "../assets/font.ttf";
    if (std::ifstream("assets/font.ttf")) fontPath = "assets/font.ttf";
    sf::Font font;
    if (!font.openFromFile(fontPath)) {
        std::cerr << "Could not load the font. Start the program from the Version1 folder or from Version1/build.\n";
        return 1;
    }

    int playerX = 1, playerY = 1;               // the player's tile coordinates
    int steps = 0;                              // how many steps were taken

    // Main loop: one pass is one frame.
    while (window.isOpen()) {
        // 1. Events. pollEvent() gives one event at a time until none are left.
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                int dx = 0, dy = 0;
                switch (key->code) {
                case sf::Keyboard::Key::Up:    case sf::Keyboard::Key::W: dy = -1; break;
                case sf::Keyboard::Key::Down:  case sf::Keyboard::Key::S: dy = 1;  break;
                case sf::Keyboard::Key::Left:  case sf::Keyboard::Key::A: dx = -1; break;
                case sf::Keyboard::Key::Right: case sf::Keyboard::Key::D: dx = 1;  break;
                case sf::Keyboard::Key::Escape: window.close(); break;
                default: break;
                }
                // 2. Update: move only if the target tile is not a wall.
                if ((dx != 0 || dy != 0) && isWalkable(playerX + dx, playerY + dy)) {
                    playerX += dx;
                    playerY += dy;
                    steps++;
                }
            }
        }

        // 3. Draw: clear the window, draw everything, show it.
        window.clear(sf::Color(10, 8, 20));

        sf::RectangleShape tile({ (float)TILE - 1, (float)TILE - 1 });   // one shape, reused for every tile
        for (int y = 0; y < (int)MAP.size(); y++) {
            for (int x = 0; x < (int)MAP[y].size(); x++) {
                char c = MAP[y][x];
                tile.setPosition({ (float)(x * TILE), (float)(y * TILE) });
                tile.setFillColor(c == '#' ? sf::Color(70, 70, 100) : c == '>' ? sf::Color(235, 200, 60) : sf::Color(120, 105, 95));
                window.draw(tile);
            }
        }

        sf::RectangleShape player({ (float)TILE - 9, (float)TILE - 9 });
        player.setPosition({ (float)(playerX * TILE + 4), (float)(playerY * TILE + 4) });
        player.setFillColor(sf::Color(70, 140, 255));
        window.draw(player);

        // Text: SFML 3 creates an sf::Text with its font and string.
        sf::Text info(font, "Steps: " + std::to_string(steps) + "   (arrows or WASD to move, Esc to quit)", 16);
        info.setPosition({ 8.f, 8.f + (float)(MAP.size() * TILE) });
        window.draw(info);

        window.display();                       // show the finished frame
    }
    return 0;
}
