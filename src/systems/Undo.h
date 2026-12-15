#pragma once
// ============================================================================
// Undo.h - Module M13: undo for the player's last steps
//
// DSA: Stack (last in, first out), see ds/Stack.h.
//      Before every step the game pushes a Snapshot of the player. Pressing U
//      pops the most recent one, so steps are undone in reverse order.
// Used by: World::undo, pushed in Actions.h (movePlayer), popped in Actions.h (undo).
// ============================================================================
#include "../map/Grid.h"
#include "../ds/Stack.h"

// The few values that a plain step can change. Fights, items and chests clear
// the history instead (see Actions.h), so a snapshot never has to restore them.
struct Snapshot { Position pos; int hp, arrows, coins; };

class UndoHistory {
    Stack<Snapshot> s;
public:
    static const int MAX = 20;           // keep only the last 20 steps

    // O(1). When the stack grows past MAX the OLDEST snapshot (the bottom) is dropped.
    void push(const Snapshot& v) { s.push(v); if (s.size() > MAX) s.dropBottom(); }
    Snapshot pop() { return s.pop(); }   // O(1), returns the newest snapshot
    bool empty() const { return s.empty(); }
    int size() const { return s.size(); }
    void clear() { s.clear(); }
};
