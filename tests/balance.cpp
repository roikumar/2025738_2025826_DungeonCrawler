// Balance report: a simple bot plays whole runs so difficulty can be tuned with numbers.
// The bot is deliberately basic: it knows the map, fights what is next to it or in line,
// opens chests, heals at low HP, equips better gear, then takes the stairs.
//
// For each difficulty (Easy, Normal, Hard) it plays N complete runs (N = first command-line
// argument, default 30) and prints win rate, average floor/level/kills/score and on which
// floor the bot died. If a number looks too easy or too hard, the values in
// systems/Difficulty.h are what you change.
// Build and run: g++ -std=c++17 -O2 tests/balance.cpp -o balance && ./balance 30
//
// DSA: none of its own; it drives the whole game (BFS pathing, min-heap turns, ...) through
//      botStep() in ai/Bot.h.
#include <cstdio>
#include <cstdlib>
#include "../src/ai/Bot.h"

int main(int argc, char** argv) {
    int runs = argc > 1 ? std::atoi(argv[1]) : 30;
    for (int d = 0; d < 3; d++) {                               // 0 = Easy, 1 = Normal, 2 = Hard
        int wins = 0, alive = 0, floorSum = 0, levelSum = 0, killSum = 0, scoreSum = 0;
        int deathFloor[10] = { 0 };                             // how many runs ended with a death on each floor
        for (int r = 0; r < runs; r++) {
            World w;
            w.newRun((Difficulty)d, 1000 + r);                  // a different fixed seed per run, so reports are repeatable
            Actions::beginFloor(w);
            for (int i = 0; i < 30000 && !w.over(); i++) botStep(w);    // one bot action per step; the limit stops a stuck bot
            wins += w.won;
            floorSum += w.floor; levelSum += w.player.level; killSum += w.player.kills; scoreSum += w.score();
            if (!w.won && w.player.alive) alive++;                 // ran out of steps (a stuck bot)
            else if (!w.won) deathFloor[std::min(w.floor, 9)]++;
        }
        std::printf("%-7s runs %d  wins %3d%%  still alive at step limit %d  avg floor %.1f  avg level %.1f  avg kills %.0f  avg score %d\n  deaths by floor:",
                    difficultyName((Difficulty)d), runs, 100 * wins / runs, alive, (double)floorSum / runs,
                    (double)levelSum / runs, (double)killSum / runs, scoreSum / runs);
        for (int f = 1; f <= 8; f++) std::printf(" %d:%d", f, deathFloor[f]);
        std::printf("\n");
    }
}
