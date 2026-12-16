// benchmark.cpp: measures how fast the algorithms are and writes the numbers to
// benchmarks.csv (in the folder it is run from), for the project report.
// It has four parts:
//   1. path:   BFS against DFS on generated dungeons (path length and tiles visited).
//   2. sort:   the five sorting algorithms on 10 / 100 / 1000 / 10000 random numbers (microseconds).
//   3. tree:   height of a BST against an AVL tree after inserting 1..1000 in order.
//   4. search: linear search in a linked list against binary search in an array.
// Build and run: g++ -std=c++17 -O2 tests/benchmark.cpp -o benchmark && ./benchmark
//
// DSA: BFS using Queue and DFS using Stack (bfsSearch, dfsSearch); bubble / selection /
//      insertion / merge / quick sort; BST vs AVL tree; linked list scan vs binary search.
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include "../src/map/DungeonGenerator.h"
#include "../src/ds/BST.h"
#include "../src/ds/AVL.h"
#include "../src/ds/Sorting.h"

// Runs f() reps times and returns the average time of one run in microseconds.
// Several repetitions smooth out timer noise for the very fast cases.
template <class F> static double micros(F f, int reps) {
    auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < reps; i++) f();
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count() / reps;
}
struct Key { int id; };     // minimal item type for BST<Key>, which only needs an int id
int main() {
    std::ofstream out("benchmarks.csv");
    out << "benchmark,size,method,value,unit\n";

    // --- 1. Path finding: average over 50 random dungeons per map size ---
    // v[0..3] = BFS path length, BFS tiles visited, DFS path length, DFS tiles visited (summed, divided by 50 below)
    for (int size : { 50, 100 }) {
        double v[4] = { 0 };
        for (int seed = 1; seed <= 50; seed++) {
            std::mt19937 rng(seed);
            DungeonPlan p = generateDungeon({ size, size, 6, 5 }, 1, 1.0f, rng);    // a size x size map; the last two numbers are the BSP depth and chest count
            SearchResult b = bfsSearch(p.grid, p.start, p.stairs), d = dfsSearch(p.grid, p.start, p.stairs);
            v[0] += b.pathLength; v[1] += b.visited; v[2] += d.pathLength; v[3] += d.visited;
        }
        std::string s = std::to_string(size) + "x" + std::to_string(size);
        out << "path," << s << ",BFS," << v[0] / 50 << ",path length\n"
            << "path," << s << ",BFS," << v[1] / 50 << ",tiles visited\n"
            << "path," << s << ",DFS," << v[2] / 50 << ",path length\n"
            << "path," << s << ",DFS," << v[3] / 50 << ",tiles visited\n";
    }

    // --- 2. Sorting: every algorithm sorts a fresh copy of the same random numbers ---
    std::mt19937 rng(7);
    auto less = [](int a, int b) { return a < b; };
    for (int n : { 10, 100, 1000, 10000 }) {
        std::vector<int> base(n);
        for (int& x : base) x = (int)(rng() % 100000);
        int reps = n <= 100 ? 2000 : n == 1000 ? 50 : 3;      // fewer repetitions for the big, slow sizes
        // `sorter` is a lambda that sorts the vector it is given; the copy "auto a = base" is part of the timing
        // but is the same for every algorithm, so the comparison stays fair
        auto run = [&](const char* name, auto sorter) {
            out << "sort," << n << "," << name << "," << micros([&] { auto a = base; sorter(a); }, reps) << ",microseconds\n";
        };
        run("bubble", [&](std::vector<int>& a) { bubbleSort(a, less); });
        run("selection", [&](std::vector<int>& a) { selectionSort(a, less); });
        run("insertion", [&](std::vector<int>& a) { insertionSort(a, less); });
        run("merge (linked list)", [&](std::vector<int>& a) { mergeSort(a, less); });
        run("quick", [&](std::vector<int>& a) { quickSort(a, less); });
    }

    // --- 3. Tree height: sorted input is the worst case for a plain BST ---
    BST<Key> bst; AVL<int> avl;
    for (int i = 1; i <= 1000; i++) { bst.insert({ i }); avl.insert(i); }
    out << "tree,1000,BST," << bst.height() << ",height\ntree,1000,AVL," << avl.height() << ",height\n";

    // --- 4. Searching for a random key: walk a linked list vs binary search in a sorted array ---
    for (int n : { 20, 1000, 10000 }) {
        LinkedList<int> l; std::vector<int> a;
        for (int i = 0; i < n; i++) { l.pushBack(i); a.push_back(i); }
        // sink is volatile so the compiler cannot delete the search loops as "unused"
        volatile long sink = 0;
        out << "search," << n << ",linear (list)," << micros([&] {
            int key = (int)(rng() % n);
            for (ListNode<int>* p = l.head; p; p = p->next) if (p->data == key) { sink = sink + 1; break; }
        }, 5000) << ",microseconds\n";
        out << "search," << n << ",binary (array)," << micros([&] {
            int key = (int)(rng() % n), lo = 0, hi = n - 1;
            while (lo <= hi) { int m = (lo + hi) / 2; if (a[m] == key) { sink = sink + 1; break; } if (a[m] < key) lo = m + 1; else hi = m - 1; }
        }, 5000) << ",microseconds\n";
    }
    std::cout << "Wrote benchmarks.csv\n";
}
