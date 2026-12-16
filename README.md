# Version 5 - Refinement and Improvements

Part of the Dungeon Crawler project (CS-214, C++17 and SFML 3). See `Documentation/Project_Viva_Guide.md`, section I, for the whole development history.

## What is new in this version

- `AVL` tree and `Leaderboard`: top 10 scores saved to `scores.txt`, name entry after a run
- Experience and levels, slow health regeneration when no enemy is in view, 40% chance to pick an arrow up again
- Balance fixes: orcs only from floor 3, archers need a turn to reload, boss tuned to 70 HP / 10 attack
- New actions: wait (Space) and drop an item (X); fix: pressing H while typing a name no longer opens the help screen
- `KeyMap.h` and `console_main.cpp`: a text-only console version that uses `iostream` and the same game logic
- `Bot.h` (a simple player bot) and the `tests/` folder: `test_ds`, `test_world`, `test_game`, `benchmark`, `balance`

## Controls

As in Version 4, plus Space: wait one turn, X: drop the selected item. Type your name when the leaderboard asks for it.

## Build and run

From the project root folder (the one with `build.bat`):

```bat
build.bat 5 run
```

or by hand (adjust the SFML folder):

```bat
cd Version5
mkdir build
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -ID:/SFML-3.1.0/include -LD:/SFML-3.1.0/lib -lsfml-graphics -lsfml-window -lsfml-system -o build/dungeon.exe
copy D:\SFML-3.1.0\bin\*.dll build
build\dungeon.exe
```

With SFML installed by MSYS2 (pacman) leave out the `-I` and `-L` options and the DLL copy.

## Tests

Run these from inside the `Version5` folder:

```bat
g++ -std=c++17 -O2 tests/test_ds.cpp -o build/test_ds.exe && build\test_ds.exe
g++ -std=c++17 -O2 tests/test_world.cpp -o build/test_world.exe && build\test_world.exe
g++ -std=c++17 -O2 tests/test_game.cpp -o build/test_game.exe && build\test_game.exe
```

(The tests do not need SFML. Create the `build` folder first.)

## Files in this version (36 source files, about 3098 lines without tests)

```text
console_main.cpp
main.cpp
assets/font-license.txt
assets/font.ttf
src/Game.h
src/ai/Bot.h
src/ai/Pathfinding.h
src/ds/AVL.h
src/ds/BST.h
src/ds/LinkedList.h
src/ds/MinHeap.h
src/ds/Queue.h
src/ds/Sorting.h
src/ds/Stack.h
src/entities/Enemy.h
src/entities/Entity.h
src/entities/Player.h
src/items/Inventory.h
src/items/Item.h
src/items/ItemDatabase.h
src/items/LootTable.h
src/map/BSPTree.h
src/map/DungeonGenerator.h
src/map/FogOfWar.h
src/map/Grid.h
src/systems/Actions.h
src/systems/Combat.h
src/systems/Difficulty.h
src/systems/EventLog.h
src/systems/Leaderboard.h
src/systems/TurnManager.h
src/systems/Undo.h
src/systems/World.h
src/ui/Assets.h
src/ui/Input.h
src/ui/KeyMap.h
src/ui/Renderer.h
src/ui/Text.h
tests/balance.cpp
tests/benchmark.cpp
tests/check.h
tests/test_ds.cpp
tests/test_game.cpp
tests/test_world.cpp
```

## Suggested commit message

```text
Version 5: AVL leaderboard, XP and regeneration, balance fixes, console version, bot and tests
```
