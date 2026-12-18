#pragma once
// ============================================================================
// Game.h - Module M1: the game state machine
//
// The Game class decides WHAT HAPPENS when a key is pressed in each screen
// (menu, difficulty choice, playing, pause, inventory, game over, name entry,
// leaderboard). It contains no drawing code and no SFML. The window version
// (main.cpp) and the console version (console_main.cpp) both translate their
// own keyboard input into a Key value and call Game::press().
//
// State diagram:
//
//   MENU --Enter--> DIFFICULTY --Enter--> PLAYING <--> PAUSED
//     |                                      |  ^
//     |                                      v  |
//     +--Enter--> LEADERBOARD <-- NAME_ENTRY <-- GAME_OVER      PLAYING <--> INVENTORY
//
// DSA used here: the leaderboard (AVL tree) through board.qualifies/add/save,
// and the inventory merge sort through inv.sortBy().
// ============================================================================
#include <string>
#include "systems/Actions.h"
#include "systems/Leaderboard.h"

enum GameState { MENU, DIFFICULTY, PLAYING, PAUSED, INVENTORY, GAME_OVER, NAME_ENTRY, LEADERBOARD, QUIT };

// Keys the game understands. The front ends map real keyboard keys to these.
enum Key { K_NONE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ENTER, K_ESC, K_BACKSPACE,
           K_SHOOT, K_INVENTORY, K_INTERACT, K_UNDO, K_WAIT, K_DEBUG, K_HELP,
           K_SORT_NAME, K_SORT_VALUE, K_SORT_TYPE, K_DROP };

class Game {
public:
    GameState state = MENU;
    World world;
    Leaderboard board;
    std::string scoreFile, nameBuffer;       // nameBuffer = the name being typed
    int cursor = 0;                          // highlighted menu entry / inventory slot
    bool aiming = false, debug = false, showHelp = false;
    static const int INV_COLUMNS = 5;        // the inventory screen is a grid
    unsigned fixedSeed = 0;                  // 0 = random seed each run

    // Loads the saved scores when the program starts.
    explicit Game(const std::string& file = "scores.txt") : scoreFile(file) { board.load(scoreFile); }

    // Begin a new run with the chosen difficulty.
    void start(Difficulty d) {
        unsigned seed = fixedSeed ? fixedSeed : std::random_device{}();
        world.newRun(d, seed);
        Actions::beginFloor(world);
        aiming = false;
        state = PLAYING;
    }

    // Typed characters, only used on the name-entry screen.
    // '|' is rejected because it is the separator in the scores file.
    void text(char c) {
        if (state == NAME_ENTRY && c >= 32 && c < 127 && c != '|' && (int)nameBuffer.size() < Leaderboard::MAX_NAME)
            nameBuffer += c;
    }

    // The one entry point for input: what a key does depends on the current state.
    void press(Key k) {
        if (k == K_DEBUG) { debug = !debug; return; }
        if (k == K_HELP && state != NAME_ENTRY) { showHelp = !showHelp; return; }   // H is a letter in a name
        if (showHelp) { if (k != K_NONE) showHelp = false; return; }       // any key closes help
        switch (state) {
        case MENU:
            if (move(k, 3)) break;                       // Up/Down moves the cursor over 3 entries
            if (k == K_ENTER) {
                if (cursor == 0) { state = DIFFICULTY; cursor = 1; }   // start with "Normal" highlighted
                else if (cursor == 1) state = LEADERBOARD;
                else state = QUIT;
            } else if (k == K_ESC) state = QUIT;
            break;
        case DIFFICULTY:
            if (move(k, 3)) break;
            if (k == K_ENTER) start((Difficulty)cursor);   // cursor 0, 1, 2 = EASY, NORMAL, HARD
            else if (k == K_ESC) toMenu();
            break;
        case PLAYING: playing(k); break;
        case PAUSED:
            if (move(k, 3)) break;
            if (k == K_ESC) state = PLAYING;
            else if (k == K_ENTER) {
                if (cursor == 0) state = PLAYING;         // Resume
                else if (cursor == 1) showHelp = true;    // Controls
                else abandon();                           // Abandon run
            }
            break;
        case INVENTORY: inventory(k); break;
        case GAME_OVER:
            if (k != K_ENTER) break;
            if (board.qualifies(world.score())) { state = NAME_ENTRY; nameBuffer.clear(); }
            else state = LEADERBOARD;
            break;
        case NAME_ENTRY:
            if (k == K_BACKSPACE && !nameBuffer.empty()) nameBuffer.pop_back();
            else if (k == K_ENTER) {
                board.add(nameBuffer, world.score(), difficultyName(world.difficulty), world.floor);
                board.save(scoreFile);
                state = LEADERBOARD;
            }
            break;
        case LEADERBOARD:
            if (k == K_ENTER || k == K_ESC) toMenu();
            break;
        case QUIT: break;
        }
    }
private:
    void toMenu() { state = MENU; cursor = 0; }

    void abandon() {                         // give up the run; the score still counts
        world.player.hp = 0;
        world.player.alive = false;
        world.log.add("You abandon your quest.", LOG_BAD);
        state = GAME_OVER;
    }

    // Moves the cursor in a vertical menu with n entries. Returns true if the key was Up or Down.
    // The % n makes the cursor wrap around: below the last entry comes the first one again.
    bool move(Key k, int n) {
        if (n <= 0 || (k != K_UP && k != K_DOWN)) return false;
        cursor = (cursor + (k == K_UP ? n - 1 : 1)) % n;
        return true;
    }

    // Keys while exploring the dungeon.
    void playing(Key k) {
        bool used = false;                   // did the action use up the player's turn?
        if (k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT) {
            // (a == b) is 1 or 0, so this turns the key into a direction: dx, dy in {-1, 0, 1}
            int dx = (k == K_RIGHT) - (k == K_LEFT), dy = (k == K_DOWN) - (k == K_UP);
            used = aiming ? Actions::shoot(world, dx, dy) : Actions::move(world, dx, dy);
            aiming = false;
        } else if (k == K_SHOOT) {
            aiming = !aiming;                // F, then a direction key
            if (aiming) world.log.add("Aim: press a direction.");
        } else if (k == K_ESC) {
            if (aiming) aiming = false; else { state = PAUSED; cursor = 0; }
        } else if (k == K_INVENTORY) { state = INVENTORY; cursor = 0; aiming = false; }
        else if (k == K_INTERACT) {
            int before = world.floor;
            Actions::descend(world);
            if (world.floor != before) Actions::beginFloor(world);   // arrived on a new floor
        } else if (k == K_UNDO) Actions::undoMove(world);
        else if (k == K_WAIT) used = Actions::wait(world);
        if (used) Actions::endTurn(world);   // enemies act only after an action that used the turn
        if (world.over()) state = GAME_OVER;
    }

    // Keys in the inventory screen (a grid with INV_COLUMNS columns).
    void inventory(Key k) {
        Inventory& inv = world.player.inv;
        int n = inv.slots();
        if (cursor >= n) cursor = n > 0 ? n - 1 : 0;       // the pack may have shrunk (item used up)
        if (n > 0 && (k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT)) {
            const int C = INV_COLUMNS, col = cursor % C;
            if (k == K_LEFT) cursor = (cursor + n - 1) % n;
            else if (k == K_RIGHT) cursor = (cursor + 1) % n;
            else if (k == K_DOWN) cursor = cursor + C < n ? cursor + C : col;   // last row: wrap to the top row
            else {
                int c = cursor - C;
                if (c < 0) { c = ((n - 1) / C) * C + col; if (c >= n) c -= C; }   // top row: wrap to the bottom row
                cursor = c;
            }
            return;
        }
        if (k == K_ESC || k == K_INVENTORY) state = PLAYING;
        else if (k == K_SORT_NAME) inv.sortBy(BY_NAME);     // merge sort on the linked list
        else if (k == K_SORT_VALUE) inv.sortBy(BY_VALUE);
        else if (k == K_SORT_TYPE) inv.sortBy(BY_TYPE);
        else if (k == K_DROP && Actions::dropSlot(world, cursor)) {
            state = PLAYING;
            Actions::endTurn(world);                        // dropping an item takes a turn
            if (world.over()) state = GAME_OVER;
        }
        else if (k == K_ENTER && Actions::useSlot(world, cursor)) {
            state = PLAYING;
            Actions::endTurn(world);                        // using an item takes a turn
            if (world.over()) state = GAME_OVER;
        }
    }
};
