#pragma once
// Stack.h: a hand-written stack (last in, first out) built from linked nodes.
//
// DSA: stack (LIFO, linked list). Used by:
//   - UndoHistory in systems/Undo.h: each move pushes a Snapshot, undo pops the newest.
//     It also calls dropBottom() to forget the oldest snapshot once 20 are stored.
//   - dfsSearch() in ai/Pathfinding.h: the explicit stack that replaces recursion
//     in the depth-first search.
//
// The top of the stack is the first node of the chain, so push and pop only touch
// the front and both cost O(1).
template <class T>
class Stack {
    struct Node { T data; Node* next; };    // next points to the entry below this one
    Node* topNode = nullptr;                // the newest entry (nullptr when empty)
    int count = 0;
public:
    Stack() = default;
    // Copying is disabled so two stacks never own (and delete) the same nodes.
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    // Puts v on top. O(1): the new node points at the old top and becomes the top.
    void push(const T& v) { topNode = new Node{ v, topNode }; count++; }
    // Removes and returns the top entry. O(1).
    T pop() {                              // caller checks empty() first
        Node* n = topNode;
        T v = n->data;                     // copy out before the node is deleted
        topNode = n->next;
        delete n; count--;
        return v;
    }
    // Removes the oldest entry (the one at the bottom). O(n), because a singly linked
    // chain has no pointer to the end, so we walk down to the second-last node.
    // Cheap enough here: the undo stack never holds more than 21 entries.
    void dropBottom() {                    // forget the oldest entry, O(n)
        if (!topNode) return;
        if (!topNode->next) { delete topNode; topNode = nullptr; }    // only one entry
        else {
            Node* p = topNode;
            while (p->next->next) p = p->next;                        // stop at the second-last node
            delete p->next; p->next = nullptr;
        }
        count--;
    }
    void clear() { while (!empty()) pop(); }        // O(n)
    bool empty() const { return topNode == nullptr; }
    int size() const { return count; }
};
