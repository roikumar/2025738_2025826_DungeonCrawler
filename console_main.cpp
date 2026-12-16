// ============================================================================
// console_main.cpp - the console version: same game, no SFML
//
// Type letters and press Enter. Each letter is one key (see keyFromChar in
// ui/KeyMap.h). The game logic is exactly the same as in the window version;
// only input and output are different (std::cin / std::cout instead of SFML).
//
//   dungeon_console [seed]
// ============================================================================
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include "src/ui/Text.h"
#include "src/ui/KeyMap.h"

// Print the current screen as text. The functions screenLines, helpLines, glyphAt and
// hudLine come from ui/Text.h and are shared with the window version.
static void draw(const Game& g) {
    std::cout << "\n";
    if (g.showHelp) {                           // controls overlay
        for (const std::string& s : helpLines()) std::cout << s << "\n";
        return;
    }
    if (g.state != PLAYING) {                   // menu, inventory, game over, ...
        for (const std::string& s : screenLines(g)) std::cout << s << "\n";
        return;
    }
    // While playing: print a 60 x 21 window of the map, centred on the player but
    // never scrolled past the map edges (the std::max / std::min pair clamps it).
    const World& w = g.world;
    const int VW = 60, VH = 21;
    int ox = std::max(0, std::min(w.player.pos.x - VW / 2, w.grid.w - VW));
    int oy = std::max(0, std::min(w.player.pos.y - VH / 2, w.grid.h - VH));
    for (int y = oy; y < oy + VH && y < w.grid.h; y++) {
        for (int x = ox; x < ox + VW && x < w.grid.w; x++) std::cout << glyphAt(w, x, y);
        std::cout << "\n";
    }
    std::cout << hudLine(w) << "\n";                                        // HP, coins, arrows, floor
    for (int i = 0; i < w.log.size(); i++) std::cout << "  " << w.log.at(i) << "\n";   // the message queue
    if (g.debug) {
        std::cout << "[debug] seed " << w.seed << "  time " << w.turns.currentTime
                  << "  BFS explored " << w.debugExplored.size() << "  heap:";
        for (const TurnEvent& e : w.turns.queue().contents()) std::cout << " (" << e.time << ",#" << e.id << ")";
        std::cout << "\n";
    }
}

int main(int argc, char** argv) {
    Game g;
    if (argc > 1) g.fixedSeed = (unsigned)std::strtoul(argv[1], nullptr, 10);   // optional seed
    std::cout << "Keys: w/a/s/d move, f shoot, i inventory, e stairs, u undo, . wait, g debug, h help,\n"
                 "      Enter confirm, q pause/back, 1/2/3 sort inventory. Press Enter after typing.\n";
    std::string line;
    draw(g);
    // Game loop: read one line, turn every letter into a Key, draw the result.
    while (g.state != QUIT) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;       // end of input (Ctrl+Z / Ctrl+D)
        if (g.state == NAME_ENTRY) {                    // typing a name: the whole line is the name
            for (char c : line) g.text(c);
            g.press(K_ENTER);
        } else if (line.empty()) g.press(K_ENTER);      // an empty line counts as Enter
        else for (char c : line) {
            Key k = keyFromChar(c);
            GameState before = g.state;
            g.press(k);
            // If the screen changed (for example into the inventory), ignore the remaining
            // letters of this line so that one typo does not trigger actions on the new screen.
            if (g.state != before && g.state != PLAYING) break;
        }
        draw(g);
    }
}
