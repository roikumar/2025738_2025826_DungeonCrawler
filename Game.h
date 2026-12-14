#pragma once
// ============================================================================
// Game.h - Module M1: the game state machine
//
// The Game class decides WHAT HAPPENS when a key is pressed in each screen.
// It contains no drawing code and no SFML. The window version (main.cpp)
// translates its keyboard input into a Key value and calls Game::press().
//
// States: PLAYING (exploring the dungeon) and QUIT.
//
// ============================================================================
#include <string>
#include <random>
#include "systems/Actions.h"

enum GameState { PLAYING, GAME_OVER, QUIT };

// Keys the game understands. The front ends map real keyboard keys to these.
enum Key { K_NONE, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ESC, K_INTERACT,
           K_DEBUG, K_ENTER,
};

class Game {
public:
    GameState state = PLAYING;
    World world;
    bool debug = false;
    unsigned fixedSeed = 0;                  // 0 = random seed each run

    explicit Game(const std::string& = "scores.txt") {}

    // Begin a new run.
    void start(Difficulty d) {
        unsigned seed = fixedSeed ? fixedSeed : std::random_device{}();
        world.newRun(d, seed);
        Actions::beginFloor(world);
        state = PLAYING;
    }

    void text(char) {}                       // no text input yet

    // The one entry point for input.
    void press(Key k) {
        if (k == K_DEBUG) { debug = !debug; return; }
        if (state == GAME_OVER && k == K_ENTER) { start(NORMAL); return; }   // Enter = play again
        if (state == PLAYING) playing(k);
    }
private:

    // Keys while exploring the dungeon.
    void playing(Key k) {
        bool used = false;                   // did the action use up the player's turn?
        if (k == K_UP || k == K_DOWN || k == K_LEFT || k == K_RIGHT) {
            // (a == b) is 1 or 0, so this turns the key into a direction: dx, dy in {-1, 0, 1}
            int dx = (k == K_RIGHT) - (k == K_LEFT), dy = (k == K_DOWN) - (k == K_UP);
            used = Actions::move(world, dx, dy);
        } else if (k == K_ESC) {
            state = QUIT;
        } else if (k == K_INTERACT) {
            int before = world.floor;
            Actions::descend(world);
            if (world.floor != before) Actions::beginFloor(world);   // arrived on a new floor
        }
        if (used) Actions::endTurn(world);   // enemies act only after an action that used the turn
        if (world.over()) state = GAME_OVER;
    }

};
