# Version 4 - Extended Functionality

Part of the Dungeon Crawler project (CS-214, C++17 and SFML 3). See `Documentation/Project_Viva_Guide.md`, section I, for the whole development history.

## What is new in this version

- Items and inventory: `BST` item database, `Inventory` as a linked list of stacks, merge sort (and four more sorting algorithms in `Sorting.h`)
- Treasure chests, loot on the floor, weighted random loot tables (`LootTable.h`), coins
- Equipment (swords, armor, bow), shooting arrows (F + direction), potions and food, torch (bigger sight radius)
- Undo of the last steps (`Undo.h`, a stack) with the rule that undo is blocked while an enemy is in view
- Screens: main menu, difficulty choice, pause menu, inventory grid, help screen (H)
- Edge cases: full pack leaves items on the floor, using food at full HP does nothing, wall bumps cost no turn

## Controls

Arrow keys or WASD: move / attack / open chests. F then a direction: shoot. I: inventory (Enter use/equip, 1 2 3 sort). U: undo. H: help. E or >: stairs. F1: debug. Esc: pause.

## Build and run

From the project root folder (the one with `build.bat`):

```bat
build.bat 4 run
```

or by hand (adjust the SFML folder):

```bat
cd Version4
mkdir build
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -ID:/SFML-3.1.0/include -LD:/SFML-3.1.0/lib -lsfml-graphics -lsfml-window -lsfml-system -o build/dungeon.exe
copy D:\SFML-3.1.0\bin\*.dll build
build\dungeon.exe
```

With SFML installed by MSYS2 (pacman) leave out the `-I` and `-L` options and the DLL copy.

## Files in this version (31 source files, about 2594 lines without tests)

```text
main.cpp
assets/font-license.txt
assets/font.ttf
src/Game.h
src/ai/Pathfinding.h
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
src/systems/TurnManager.h
src/systems/Undo.h
src/systems/World.h
src/ui/Assets.h
src/ui/Input.h
src/ui/Renderer.h
src/ui/Text.h
```

## Suggested commit message

```text
Version 4: items, inventory, BST item database, sorting, chests, loot, undo and menus
```
