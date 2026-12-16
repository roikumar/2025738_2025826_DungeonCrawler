// ============================================================================
// main.cpp - the SFML 3 window version of the game (program entry point)
//
//   dungeon [seed]
//
//   seed   an optional number: the same seed always gives the same dungeon
//
// Program flow:
//   1. read the command line
//   2. create the Game (logic) and the window (SFML)
//   3. load the font (Renderer::init)
//   4. main loop, once per frame:  events -> input -> draw -> display
//   5. leave the loop when the window is closed or the game state becomes QUIT
// ============================================================================
#include <iostream>
#include <cstdlib>
#include <optional>
#include <string>
#include "src/ui/Renderer.h"
#include "src/ui/Input.h"

int main(int argc, char** argv) {
    // The folder of the .exe. The renderer looks for the "assets" folder there or one level up.
    std::string exe = argv[0];
    size_t slash = exe.find_last_of("/\\");
    std::string dir = slash == std::string::npos ? "" : exe.substr(0, slash + 1);

    // ---- 1. command line ----
    unsigned seed = 0;
    if (argc > 1) seed = (unsigned)std::strtoul(argv[1], nullptr, 10);

    // ---- 2. game logic and window ----
    Game game(dir + "scores.txt");
    game.fixedSeed = seed;                      // 0 means: random dungeon each run

    // sf::RenderWindow is the window we draw into. VideoMode is its size in pixels.
    sf::RenderWindow window(sf::VideoMode({ 1024, 768 }), "Dungeon Crawler");
    window.setFramerateLimit(60);               // at most 60 frames per second
    window.setKeyRepeatEnabled(false);          // one key press = one turn
    Renderer renderer(window);

    // ---- 3. load the font ----
    std::string error;
    if (!renderer.init(dir, error)) {
        std::cerr << error << "\n";
        return 1;
    }

    sf::Clock clock;                            // measures the time between two frames (delta time)

    // ---- 4. main loop: one pass = one frame ----
    while (window.isOpen() && game.state != QUIT) {
        // Events: everything the operating system tells us (key pressed, window closed...).
        // In SFML 3 pollEvent() returns an optional: empty when there are no more events.
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::F12) renderer.requestScreenshot("screenshot.png");
                else game.press(translateKey(*key));    // SFML key -> game Key -> Game::press
            }
            else if (const auto* typed = event->getIf<sf::Event::TextEntered>()) {
                if (typed->unicode < 128) game.text((char)typed->unicode);   // for the name-entry screen
            }
        }
        // Draw: the renderer clears the window, draws the current screen and calls display().
        renderer.draw(game, clock.restart().asSeconds());
    }
    // ---- 5. end of main: the window and the Game are destroyed automatically ----
}
