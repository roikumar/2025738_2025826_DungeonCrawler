#pragma once
// ============================================================================
// TurnManager.h - Module M5: who moves next?
//
// DSA: Min-heap (priority queue), see ds/MinHeap.h.
//      Every entity has a "next action time". The heap always gives back the
//      entry with the SMALLEST time in O(log n), so fast entities (high speed)
//      act more often than slow ones. After acting, an entity is put back into
//      the heap with a later time (reschedule).
// Used by: World::turns; the turn loop in Actions.h (endTurn) calls next().
// ============================================================================
#include "../ds/MinHeap.h"
#include "../entities/Entity.h"

class TurnManager {
    MinHeap heap;                        // entries are TurnEvent { time, id, who }
public:
    int currentTime = 0;                 // the game clock; moves forward as entities act

    void reset() { heap.clear(); currentTime = 0; }

    // Schedule an entity to act at a given time. O(log n).
    void add(Entity* e, int time) { heap.push({ time, e->id, e }); }

    // Put an entity back after its turn. A faster entity waits a shorter time:
    // speed 10 waits 100 ticks, speed 20 waits only 50. (The "? :" avoids dividing by zero.)
    void reschedule(Entity* e) { add(e, currentTime + 1000 / (e->speed > 0 ? e->speed : 1)); }

    // Next living entity (dead ones are skipped and not pushed back). O(log n) per pop.
    Entity* next() {
        while (!heap.empty()) {
            TurnEvent e = heap.pop();            // smallest time first
            if (!e.who->alive) continue;         // a dead entity just disappears from the schedule
            currentTime = e.time;                // move the game clock to this entity's time
            return e.who;
        }
        return nullptr;                          // nobody left to act
    }

    // Remove all dead entities from the heap. Must be called before deleting them,
    // otherwise the heap would keep pointers to freed memory.
    void purgeDead() { heap.removeIf([](const TurnEvent& e) { return !e.who->alive; }); }

    const MinHeap& queue() const { return heap; }   // read-only, used by the debug view
};
