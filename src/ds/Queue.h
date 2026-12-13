#pragma once
// Queue.h: a hand-written queue (first in, first out) built from linked nodes.
//
// DSA: queue (FIFO, linked list). Used by:
//   - bfsDistances() and bfsSearch() in ai/Pathfinding.h: breadth-first search visits
//     tiles in the order they were discovered, which is what makes paths shortest.
//   - updateFog() in map/FogOfWar.h: a breadth-first flood from the player.
//   - EventLog in systems/EventLog.h: the combat log keeps the last 8 messages;
//     the oldest is dequeued when a new one arrives.
//
// We add at the rear and remove at the head. Keeping a pointer to both ends makes
// enqueue and dequeue O(1).
template <class T>
class Queue {
    struct Node { T data; Node* next; };    // next points towards the rear
    Node *head = nullptr, *rear = nullptr;  // head = oldest item, rear = newest item
    int count = 0;
public:
    Queue() = default;
    // Copying is disabled so two queues never own (and delete) the same nodes.
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { clear(); }

    // Adds v at the rear. O(1).
    void enqueue(const T& v) {
        Node* n = new Node{ v, nullptr };
        if (rear) rear->next = n; else head = n;    // empty queue: n is also the head
        rear = n; count++;
    }
    // Removes and returns the item at the front. O(1).
    T dequeue() {                         // caller checks empty() first
        Node* n = head;
        T v = n->data;                    // copy out before the node is deleted
        head = head->next;
        if (!head) rear = nullptr;        // the queue became empty
        delete n; count--;
        return v;
    }
    // Reads the i-th item from the front without removing it (0 = oldest).
    // O(i): used only to draw the 8-line log, so it stays short.
    const T& at(int i) const {            // read the i-th item from the front
        Node* n = head;
        while (i-- > 0) n = n->next;
        return n->data;
    }
    void clear() { while (!empty()) dequeue(); }    // O(n)
    bool empty() const { return count == 0; }
    int size() const { return count; }
};
