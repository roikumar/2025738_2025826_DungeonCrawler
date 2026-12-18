// ============================================================================
// main.cpp - the SFML 3 window version of the game (program entry point)
//
//   dungeon [seed] [--autoplay] [--shot out.png] [--keys "<script>"] [--size WxH]
//
//   seed        a number: the same seed gives the same dungeon
//   --autoplay  lets the built-in bot play (handy to watch the game or to test it)
//   --keys      feeds scripted key presses (letters as in the console game, '@' takes a
//               screenshot, '_' waits a moment) and then exits. Used for demos/screenshots.
//   --shot      file name for those screenshots
//   --size      window size, for example 1280x720
//
// Program flow:
//   1. read the command line
//   2. create the Game (logic) and the window (SFML)
//   3. load fonts and the sprite atlas (Renderer::init)
//   4. main loop, once per frame:  events -> input -> update -> draw -> display
//   5. leave the loop when the window is closed or the game state becomes QUIT
// ============================================================================
#include <iostream>
#include <cstdlib>
#include <optional>
#include <string>
#include "src/ui/Renderer.h"
#include "src/ui/Input.h"
#include "src/ui/KeyMap.h"
#include "src/ai/Bot.h"

// "shot.png" + 2 -> "shot_2.png" (used when a script takes several screenshots)
static std::string numbered(const std::string& path, int n) {
    size_t dot = path.find_last_of('.');
    std::string stem = dot == std::string::npos ? path : path.substr(0, dot);
    std::string ext = dot == std::string::npos ? ".png" : path.substr(dot);
    return stem + "_" + std::to_string(n) + ext;
}

int main(int argc, char** argv) {
    // The folder of the .exe. The renderer looks for the "assets" folder there, and the
    // scores file is saved there.
    std::string exe = argv[0];
    size_t slash = exe.find_last_of("/\\");
    std::string dir = slash == std::string::npos ? "" : exe.substr(0, slash + 1);

    // ---- 1. command line ----
    unsigned seed = 0, width = 1024, height = 768;
    std::string shot, script;
    bool autoplay = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--shot" && i + 1 < argc) shot = argv[++i];
        else if (a == "--keys" && i + 1 < argc) script = argv[++i];
        else if (a == "--autoplay") autoplay = true;
        else if (a == "--size" && i + 1 < argc) std::sscanf(argv[++i], "%ux%u", &width, &height);
        else seed = (unsigned)std::strtoul(a.c_str(), nullptr, 10);   // anything else is the seed
    }

    // ---- 2. game logic and window ----
    Game game(dir + "scores.txt");              // loads the saved leaderboard
    game.fixedSeed = seed;                      // 0 means: random dungeon each run

    // sf::RenderWindow is the window we draw into. VideoMode is its size in pixels.
    sf::RenderWindow window(sf::VideoMode({ width, height }), "Dungeon Crawler");
    window.setFramerateLimit(60);               // at most 60 frames per second
    window.setKeyRepeatEnabled(false);          // one key press = one turn
    Renderer renderer(window);

    // ---- 3. load fonts and sprites ----
    std::string error;
    if (!renderer.init(dir, error)) {           // fails if the assets folder cannot be found
        std::cerr << error << "\n";
        return 1;
    }
    sf::Image icon = renderer.iconImage();
    window.setIcon(icon.getSize(), icon.getPixelsPtr());

    if (autoplay) { game.press(K_ENTER); game.press(K_ENTER); }       // New Game, Normal
    float botTimer = 0;
    sf::Clock clock;                            // measures the time between two frames (delta time)
    size_t next = 0;                            // position in the --keys script
    int shotCount = 0, pause = 0, settle = 0;

    // ---- 4. main loop: one pass = one frame ----
    while (window.isOpen() && game.state != QUIT) {
        // Events: everything the operating system tells us (key pressed, window closed...).
        // In SFML 3 pollEvent() returns an optional: empty when there are no more events.
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::F12) renderer.requestScreenshot("screenshot.png");
                else game.press(translateKey(*key));    // SFML key -> game Key -> Game::press
            } else if (const auto* typed = event->getIf<sf::Event::TextEntered>()) {
                if (typed->unicode < 128) game.text((char)typed->unicode);   // for the name-entry screen
            }
        }
        // Scripted mode (--keys): one action every few frames.
        if (!script.empty()) {
            if (pause > 0) pause--;
            else if (next < script.size()) {
                char c = script[next++];
                pause = 3;
                if (c == '@') { renderer.requestScreenshot(numbered(shot.empty() ? "shot.png" : shot, ++shotCount)); pause = 4; }
                else if (c == '_') pause = 20;
                else game.press(keyFromChar(c));
            } else if (++settle > 10) {
                if (!shot.empty() && shotCount == 0) { renderer.requestScreenshot(shot); settle = -5; shotCount = 1; }
                else window.close();            // script finished: leave the loop
            }
        }
        // Update: seconds since the last frame; animations use it to run at the same speed on any computer.
        float dt = clock.restart().asSeconds();
        if (autoplay && game.state == PLAYING && (botTimer += dt) > 0.16f) {
            botTimer = 0;
            botStep(game.world);                // the bot plays one turn
            if (game.world.over()) game.state = GAME_OVER;
        }
        // Draw: the renderer clears the window, draws the current screen and calls display().
        renderer.draw(game, dt);
    }
    // ---- 5. end of main: the window and the Game are destroyed automatically ----
}
