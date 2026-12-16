#pragma once
#include <SFML/Window.hpp>
#include "../Game.h"

// Input.h: translates SFML keyboard events into the game's own Key values.
//
// Why a separate file: Game.h (the game logic) knows nothing about SFML. It only understands
// the Key enum (K_UP, K_ENTER, ...). The window front end (main.cpp) calls translateKey()
// for every key press and passes the result to Game::press().
// This keeps all SFML-specific key names in one place.
//
// No data structure is used here: just a switch statement.

// Converts one SFML 3 KeyPressed event into a game Key.
// - In SFML 3 an event carries `code`, the logical key (sf::Keyboard::Key). It follows the
//   keyboard layout, so "W" is the key that prints W. (The event also has `scancode`, the
//   physical key position, which this game does not use.)
// - `k.shift` is true when Shift was held down at the moment of the press.
// - Several physical keys can map to the same game key (arrows and WASD are equivalent).
// - Keys the game does not care about return K_NONE, which Game::press() ignores.
// One key press = one turn, because main.cpp turns off key repeat (setKeyRepeatEnabled(false)).
// F12 (screenshot) is not here: main.cpp checks for it before calling translateKey().
// Typed characters for the name-entry screen come from a different event (TextEntered), also in main.cpp.
inline Key translateKey(const sf::Event::KeyPressed& k) {
    switch (k.code) {
    // movement: arrow keys or WASD
    case sf::Keyboard::Key::Up:    case sf::Keyboard::Key::W: return K_UP;
    case sf::Keyboard::Key::Down:  case sf::Keyboard::Key::S: return K_DOWN;
    case sf::Keyboard::Key::Left:  case sf::Keyboard::Key::A: return K_LEFT;
    case sf::Keyboard::Key::Right: case sf::Keyboard::Key::D: return K_RIGHT;
    // menus and text entry
    case sf::Keyboard::Key::Escape:    return K_ESC;
    case sf::Keyboard::Key::Enter:     return K_ENTER;
    case sf::Keyboard::Key::Backspace: return K_BACKSPACE;
    // actions while playing
    case sf::Keyboard::Key::F:     return K_SHOOT;
    case sf::Keyboard::Key::I:     return K_INVENTORY;
    case sf::Keyboard::Key::E:     return K_INTERACT;
    case sf::Keyboard::Key::Period: return k.shift ? K_INTERACT : K_NONE;   // Shift + '.' is '>' on a US keyboard
    case sf::Keyboard::Key::U:     return K_UNDO;
    case sf::Keyboard::Key::Space: return K_WAIT;
    case sf::Keyboard::Key::F1:    return K_DEBUG;
    case sf::Keyboard::Key::H:     return K_HELP;
    case sf::Keyboard::Key::X:     return K_DROP;
    // inventory sorting
    case sf::Keyboard::Key::Num1:  return K_SORT_NAME;
    case sf::Keyboard::Key::Num2:  return K_SORT_VALUE;
    case sf::Keyboard::Key::Num3:  return K_SORT_TYPE;
    default: return K_NONE;
    }
}
