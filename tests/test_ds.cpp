// test_ds.cpp: checks the hand-written data structures on their own (no game needed):
// linked list, stack, queue, min-heap, BST, AVL tree and the five sorting algorithms.
// Build and run: g++ -std=c++17 tests/test_ds.cpp -o test_ds && ./test_ds
//
// DSA: singly linked list, stack, queue, min-heap (via TurnManager), BST vs AVL tree,
//      bubble / selection / insertion / merge / quick sort.
#include <algorithm>
#include <random>
#include "check.h"
#include "../src/ds/Queue.h"
#include "../src/ds/Stack.h"
#include "../src/ds/BST.h"
#include "../src/ds/AVL.h"
#include "../src/ds/Sorting.h"
#include "../src/systems/TurnManager.h"

struct Key { int id; };     // the smallest type a BST can store: it only needs an int id
int main() {
    // --- Queue (FIFO), stack (LIFO) and linked list: fill each with 1..5 ---
    Queue<int> q; Stack<int> s; LinkedList<int> l;
    for (int i = 1; i <= 5; i++) { q.enqueue(i); s.push(i); l.pushBack(i); }
    CHECK(q.dequeue() == 1 && q.size() == 4 && q.at(0) == 2);    // first in, first out
    CHECK(s.pop() == 5 && s.size() == 4);                        // last in, first out
    // removeIf must work for the first node, a middle node and the last node (the tail pointer)
    for (int v : { 1, 3, 5 }) l.removeIf([v](int x) { return x == v; });   // head, middle, last
    l.pushBack(9);                                               // pushBack after removing the old tail
    CHECK(l.size() == 3 && l.at(0) == 2 && l.at(1) == 4 && l.at(2) == 9);

    // --- Min-heap: 500 random events must come out in sorted order ---
    std::mt19937 rng(1);
    MinHeap h;
    for (int i = 0; i < 500; i++) h.push({ (int)(rng() % 100), i, nullptr });    // many equal times: ids break ties
    TurnEvent prev = h.pop();
    while (!h.empty()) { TurnEvent e = h.pop(); CHECK(earlier(prev, e)); prev = e; }

    // --- Turn manager (uses the heap): speed 5, 10 and 20 should act 1 : 2 : 4 times ---
    Entity a, b, c; a.id = 0; b.id = 1; c.id = 2;
    a.speed = 5; b.speed = 10; c.speed = 20;
    TurnManager t; t.add(&a, 200); t.add(&b, 100); t.add(&c, 50);    // first turns at time 1000/speed
    int acts[3] = { 0, 0, 0 };
    while (true) { Entity* e = t.next(); if (t.currentTime > 1000) break; acts[e->id]++; t.reschedule(e); }
    CHECK(acts[0] == 5 && acts[1] == 10 && acts[2] == 20);

    // --- BST vs AVL: insert 1..1000 in sorted order, the worst case for a plain BST ---
    BST<Key> bst; AVL<int> avl;
    for (int i = 1; i <= 1000; i++) { bst.insert({ i }); avl.insert(i); }
    CHECK(bst.height() == 1000);      // unbalanced: the tree is a chain, as tall as it has items
    CHECK(avl.height() <= 11);        // balanced: about log2(1000) = 10 levels
    CHECK(bst.find(777) && !bst.find(5000));
    std::vector<int> top;
    avl.forTop(10, [&](int v) { top.push_back(v); });             // the 10 largest, largest first
    CHECK(top.size() == 10 && top[0] == 1000 && top[9] == 991);
    AVL<int> mixed;                                               // random keys with many duplicates
    for (int i = 0; i < 2000; i++) mixed.insert((int)(rng() % 500));
    CHECK(mixed.height() <= 15);

    // --- All five sorts must give the same result as std::sort, for several sizes ---
    // (sizes 0, 1 and 2 are the edge cases; values 0..49 repeat, so duplicates are tested)
    auto less = [](int x, int y) { return x < y; };
    for (int n : { 0, 1, 2, 10, 500 }) {
        std::vector<int> base(n);
        for (int& v : base) v = (int)(rng() % 50);
        std::vector<int> want = base; std::sort(want.begin(), want.end());
        auto x = base; bubbleSort(x, less); CHECK(x == want);
        x = base; selectionSort(x, less); CHECK(x == want);
        x = base; insertionSort(x, less); CHECK(x == want);
        x = base; mergeSort(x, less); CHECK(x == want);
        x = base; quickSort(x, less); CHECK(x == want);
    }
    REPORT("data structures");
}
