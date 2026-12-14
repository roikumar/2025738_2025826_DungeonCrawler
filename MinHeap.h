#pragma once
// MinHeap.h: a hand-written binary min-heap that orders turn events by time.
//
// DSA: min-heap (priority queue). Used by TurnManager in systems/TurnManager.h:
// every entity has one TurnEvent in the heap, and the event with the earliest
// time is the entity that acts next. The turn-order display in ui/Renderer.h and
// console_main.cpp reads the heap with contents().
#include <vector>
#include <utility>
struct Entity;

// One scheduled turn: who acts, and at what game time.
// id is the entity's id; it breaks ties so equal times always come out in the same order.
struct TurnEvent { int time; int id; Entity* who; };

// "a comes before b": smaller time first, then smaller id. This is the heap's ordering.
inline bool earlier(const TurnEvent& a, const TurnEvent& b) {
    return a.time < b.time || (a.time == b.time && a.id < b.id);
}

// Binary min-heap stored in an array: the earliest event is always at index 0.
// For the element at index i, its parent is at (i - 1) / 2 and its children are at
// 2i + 1 and 2i + 2. The rule: a parent is never later than its children.
class MinHeap {
    std::vector<TurnEvent> a;
    // After adding at the end, swap upwards while the new item is earlier than its parent.
    // O(log n): the tree is only about log2(n) levels tall.
    void siftUp(int i) {
        while (i > 0 && earlier(a[i], a[(i - 1) / 2])) {
            std::swap(a[i], a[(i - 1) / 2]);
            i = (i - 1) / 2;
        }
    }
    // After the root was replaced, swap downwards with the earlier child until the
    // heap rule holds again. O(log n).
    void siftDown(int i) {
        int n = (int)a.size();
        while (true) {
            int l = 2 * i + 1, r = 2 * i + 2, s = i;   // s = index of the earliest of i, l, r
            if (l < n && earlier(a[l], a[s])) s = l;
            if (r < n && earlier(a[r], a[s])) s = r;
            if (s == i) break;                         // already earlier than both children
            std::swap(a[i], a[s]);
            i = s;
        }
    }
public:
    // Adds an event. O(log n): append at the end, then sift up.
    void push(const TurnEvent& e) { a.push_back(e); siftUp((int)a.size() - 1); }
    // Removes and returns the earliest event. O(log n).
    // Trick: move the last element to the root, shrink the array, then sift down.
    TurnEvent pop() {                      // caller checks empty() first
        TurnEvent top = a[0];
        a[0] = a.back();
        a.pop_back();
        if (!a.empty()) siftDown(0);
        return top;
    }
    // Drops matching events and rebuilds the heap. Needed before deleting an
    // entity, otherwise the heap would keep a pointer to freed memory.
    // O(n): filter into a new vector, then restore the heap rule by sifting down
    // every parent, starting from the last one (the standard "build heap" step).
    template <class Match>
    void removeIf(Match match) {
        std::vector<TurnEvent> keep;
        for (const TurnEvent& e : a) if (!match(e)) keep.push_back(e);
        a.swap(keep);
        for (int i = (int)a.size() / 2 - 1; i >= 0; i--) siftDown(i);
    }
    // Read-only view of the array (heap order, not sorted). Only used for display.
    const std::vector<TurnEvent>& contents() const { return a; }
    void clear() { a.clear(); }
    bool empty() const { return a.empty(); }
    int size() const { return (int)a.size(); }
};
