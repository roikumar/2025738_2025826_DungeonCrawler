# Version 3 - Core Feature Development

Part of the Dungeon Crawler project (CS-214, C++17 and SFML 3). See `Documentation/Project_Viva_Guide.md`, section I, for the whole development history.

## What is new in this version

- Four enemy types (Goblin, Skeleton Archer, Orc, Dungeon Lord boss) placed by the generator
- `MinHeap` and `TurnManager`: the heap decides who acts next, faster enemies act more often
- Enemy finite state machine (IDLE, CHASE, ATTACK, FLEE); chasing enemies use BFS to find the shortest path
- Melee combat (bump into an enemy), damage formula, archers shooting along rows and columns
- `Difficulty.h` table (fixed to Normal in this version), score, `EventLog` (a queue of the last 8 messages)
- Game over screen (Enter restarts), victory on the last floor, HP bars, HUD with log, F1 debug view (BFS tiles and the turn heap)

## Controls

Arrow keys or WASD: move / attack. E or >: stairs. Enter: play again after dying. F1: debug view. F12: screenshot. Esc: quit.

## Build and run

From the project root folder (the one with `build.bat`):

```bat
build.bat 3 run
```

or by hand (adjust the SFML folder):

```bat
cd Version3
mkdir build
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -ID:/SFML-3.1.0/include -LD:/SFML-3.1.0/lib -lsfml-graphics -lsfml-window -lsfml-system -o build/dungeon.exe
copy D:\SFML-3.1.0\bin\*.dll build
build\dungeon.exe
```

With SFML installed by MSYS2 (pacman) leave out the `-I` and `-L` options and the DLL copy.

## Files in this version (24 source files, about 1742 lines without tests)

```text
main.cpp
assets/font-license.txt
assets/font.ttf
src/Game.h
src/ai/Pathfinding.h
src/ds/LinkedList.h
src/ds/MinHeap.h
src/ds/Queue.h
src/ds/Stack.h
src/entities/Enemy.h
src/entities/Entity.h
src/entities/Player.h
src/map/BSPTree.h
src/map/DungeonGenerator.h
src/map/FogOfWar.h
src/map/Grid.h
src/systems/Actions.h
src/systems/Combat.h
src/systems/Difficulty.h
src/systems/EventLog.h
src/systems/TurnManager.h
src/systems/World.h
src/ui/Assets.h
src/ui/Input.h
src/ui/Renderer.h
src/ui/Text.h
```

## Suggested commit message

```text
Version 3: enemies, min-heap turn order, enemy state machine, melee combat and event log
```
