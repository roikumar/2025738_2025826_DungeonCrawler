#pragma once
// ============================================================================
// Leaderboard.h - Module M11: high scores
//
// DSA: AVL tree (self-balancing binary search tree), see ds/AVL.h.
//      Scores are kept sorted by the tree itself, so no sorting is needed to
//      show the top 10. Insert is O(log n) and the tree never becomes a long
//      chain, even if scores arrive in increasing order.
// Saved to a text file with one line per entry: name|score|difficulty|floor|id
// Used by: Game.h (name entry and leaderboard screens), drawn by the renderers.
// ============================================================================
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include "../ds/AVL.h"

struct ScoreEntry { std::string name; int score; std::string difficulty; int floor; int id; };

// The AVL tree orders entries with operator<. Two players can have the same score,
// so the unique id is the tie-breaker (an older entry ranks lower than a newer one).
inline bool operator<(const ScoreEntry& a, const ScoreEntry& b) {
    return a.score != b.score ? a.score < b.score : a.id < b.id;
}

class Leaderboard {
    AVL<ScoreEntry> tree;
    int nextId = 1;                      // gives every entry a unique id
public:
    static const int TOP = 10;           // how many entries are shown
    static const int MAX_NAME = 12;

    // Clean the name (no '|', because that is the file separator; at most 12 letters;
    // "Hero" if empty) and insert it into the tree. O(log n).
    void add(std::string name, int score, const std::string& difficulty, int floor) {
        name.erase(std::remove(name.begin(), name.end(), '|'), name.end());
        if (name.size() > MAX_NAME) name.resize(MAX_NAME);
        if (name.empty()) name = "Hero";
        tree.insert({ name, score, difficulty, floor, nextId++ });
    }

    // The best "limit" entries, best first. The tree walks itself from the largest
    // entry downwards (reverse in-order) and stops after "limit" entries.
    std::vector<ScoreEntry> top(int limit = TOP) const {
        std::vector<ScoreEntry> v;
        tree.forTop(limit, [&](const ScoreEntry& e) { v.push_back(e); });
        return v;
    }

    // Does this score belong on the board? Yes if the board is not full yet, or if it
    // beats the 10th best score.
    bool qualifies(int score) const {
        std::vector<ScoreEntry> v = top();
        return (int)v.size() < TOP || score > v.back().score;
    }

    // Write the whole tree to a file. Pre-order is used so that loading the file
    // inserts the root first and the tree comes back with a similar shape.
    bool save(const std::string& path) const {
        std::ofstream out(path);
        if (!out) return false;
        tree.forPreOrder([&](const ScoreEntry& e) {
            out << e.name << '|' << e.score << '|' << e.difficulty << '|' << e.floor << '|' << e.id << '\n';
        });
        return (bool)out;
    }

    // Read the file back. A missing file or a damaged line is simply skipped,
    // so a broken scores file can never crash the game.
    void load(const std::string& path) {
        tree.clear(); nextId = 1;
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream ss(line);
            std::string f[5];            // the five fields of one line
            bool ok = true;
            for (int i = 0; i < 5; i++) ok = ok && (bool)std::getline(ss, f[i], '|');
            if (!ok) continue;           // line did not have 5 fields
            try {
                ScoreEntry e{ f[0], std::stoi(f[1]), f[2], std::stoi(f[3]), std::stoi(f[4]) };
                tree.insert(e);
                nextId = std::max(nextId, e.id + 1);   // keep ids unique after loading
            } catch (const std::exception&) {}          // stoi failed: not a number, skip the line
        }
    }
    int size() const { return tree.size(); }
    int height() const { return tree.height(); }        // shown in the debug view to prove the tree stays balanced
};
