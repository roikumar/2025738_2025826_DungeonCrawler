# Dungeon Crawler (CS-214 DSA Semester Project)

C++17, SFML 3.1. Turn-based, 8 procedurally generated floors.

## Build on Windows with VS Code (SFML in D:\SFML-3.1.0)
1. Compiler: the MinGW package of SFML 3.1.0 needs exactly WinLibs GCC 14.2.0 UCRT
   (32-bit or 64-bit, same as your SFML download). Add its bin folder to PATH.
2. Open the DungeonCrawler folder in VS Code (with the C/C++ extension).
3. Ctrl+Shift+B builds build\dungeon.exe and copies the SFML DLLs. F5 runs it with the debugger.

Using the Visual C++ download instead (lib folder has .lib files): start VS Code from the
"x64 Native Tools Command Prompt for VS 2022" and run the task "build (MSVC)".

## CMake (alternative)

    cmake -S . -B build -DSFML_DIR=D:/SFML-3.1.0/lib/cmake/SFML
    cmake --build build --config Release

## Console version (no SFML)

    g++ -std=c++17 -O2 src/console_main.cpp -o dungeon_console

An optional number after the program name fixes the seed: `dungeon_console 42`.

## Controls (window)
Arrows/WASD move and attack, F then direction shoot, I inventory (Enter use/equip, 1/2/3 sort),
E or > stairs, U undo, Space wait, F1 debug, Esc back (during play: returns to menu and ends the run).

## Where each module is
| Module | File |
|---|---|
| M1 states | src/Game.h |
| M2 dungeon | src/map/BSPTree.h, DungeonGenerator.h |
| M3 BFS/DFS | src/ai/Pathfinding.h |
| M4 enemies | src/entities/Enemy.h (data), src/systems/Combat.h (behaviour) |
| M5 turns | src/ds/MinHeap.h, src/systems/TurnManager.h |
| M6 combat | src/systems/Combat.h, Actions.h |
| M7 items | src/items/ |
| M8 loot | src/items/LootTable.h |
| M9 fog | src/map/FogOfWar.h |
| M10 difficulty | src/systems/Difficulty.h |
| M11 leaderboard | src/ds/AVL.h, src/systems/Leaderboard.h |
| M12 log / M13 undo | src/systems/EventLog.h, Undo.h |
| M14 drawing, input | src/ui/, src/main.cpp |
| M15 tests, benchmarks | tests/ |

Code is header-only to keep the build simple: each program compiles from one .cpp file.
std::vector is used for the tile grid, the heap array and temporary arrays; confirm this
is acceptable to your instructor.

## Choices made where the guide was silent or conflicting
- Dead enemies are removed from the heap before deletion (otherwise it holds dangling pointers).
- Chests per floor follow the size table (3/5/8/10), not "every third room".
- Added numbers: player attack 4; bow +2; kill reward 2 + floor coins; floor-8 boss HP 100,
  attack 11, defense 3, speed 8 (before scaling); Chainmail -2 speed, Plate -4.
- Undo history is cleared after attacks, item use, chests, pickups and waiting.
- A cornered fleeing goblin fights back.
- Torch is a rare drop, used immediately.
- Not included: A*, endless mode, sprites, per-kill/per-floor score bonus.

## Benchmarks
Run the `benchmark` program; it writes benchmarks.csv (a sample is included). Timings depend on the machine.
