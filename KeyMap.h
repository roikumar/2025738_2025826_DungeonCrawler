#pragma once
#include "../Game.h"

// KeyMap.h: turns typed LETTERS into the game's Key values (the enum in Game.h).
//
// Two places use it, and neither needs SFML:
//   - console_main.cpp: every character you type before pressing Enter becomes one key.
//   - main.cpp: the --keys "<script>" option replays a string of letters as key presses
//     (used for automatic screenshots and demos).
// The real window uses translateKey() in Input.h instead, because SFML reports key codes,
// not characters.
//
// No data structure is used here: just a switch statement.

// Maps one character to a game key. Unknown characters give K_NONE, which the game ignores.
// The letters match the key list printed by the console game ("w/a/s/d move, f shoot, ...").
inline Key keyFromChar(char c) {
    switch (c) {
    // movement
    case 'w': return K_UP;       case 's': return K_DOWN;   case 'a': return K_LEFT;  case 'd': return K_RIGHT;
    // actions while playing
    case 'f': return K_SHOOT;    case 'i': return K_INVENTORY;
    case 'e': case '>': return K_INTERACT;                  // both letters take the stairs
    case 'u': return K_UNDO;     case '.': return K_WAIT;   case 'g': return K_DEBUG; case 'h': return K_HELP;
    // menu keys: 'q' is Escape, 'n' is Enter (so a script can write "nn" to start a game);
    // 'x' drops the selected item in the inventory
    case 'q': return K_ESC;      case 'n': return K_ENTER;   case 'x': return K_DROP;
    // inventory sorting (1 = by name, 2 = by value, 3 = by type)
    case '1': return K_SORT_NAME; case '2': return K_SORT_VALUE; case '3': return K_SORT_TYPE;
    default: return K_NONE;
    }
}
