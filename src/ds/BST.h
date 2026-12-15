#pragma once
// BST.h: a hand-written binary search tree with no balancing.
//
// DSA: binary search tree (unbalanced). Used by ItemDatabase in items/ItemDatabase.h
// to look up an item's name, value and stats by its id.
//
// Rule: for every node, ids in the left subtree are smaller and ids in the right
// subtree are larger or equal. A search can then ignore half the tree at each step.
// Search and insert cost O(h), where h is the height of the tree: about O(log n)
// when the tree is bushy, but O(n) in the worst case (inserting sorted keys makes a
// chain). That is why ItemDatabase inserts its items in a mixed order, and why
// AVL.h (which balances itself) exists for the leaderboard.
// T must have an int member called id.
template <class T>
class BST {
    struct Node { T info; Node *left, *right; };
    Node* root = nullptr;
    int count = 0;
    // Deletes the whole tree. Recursion goes down the left side only; the right side
    // is a loop, so a chain-shaped tree leaning right does not overflow the call stack.
    static void destroy(Node* n) {
        // iterative on the right side so a degenerate (chain) tree is safe
        while (n) { destroy(n->left); Node* r = n->right; delete n; n = r; }
    }
    // Height = number of levels on the longest path (empty tree = 0). O(n): visits every node.
    static int height(const Node* n) {
        if (!n) return 0;
        int l = height(n->left), r = height(n->right);
        return 1 + (l > r ? l : r);
    }
public:
    BST() = default;
    // Copying is disabled so two trees never own (and delete) the same nodes.
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST() { destroy(root); }

    // Adds a copy of it. O(h).
    // link points at the pointer we will fill in: it starts at root and follows
    // left/right until it reaches an empty (null) spot, where the new node goes.
    void insert(const T& it) {
        Node** link = &root;
        while (*link) link = it.id < (*link)->info.id ? &(*link)->left : &(*link)->right;
        *link = new Node{ it, nullptr, nullptr };
        count++;
    }
    // Returns a pointer to the stored item with this id, or nullptr if there is none. O(h).
    const T* find(int id) const {
        const Node* n = root;
        while (n && n->info.id != id) n = id < n->info.id ? n->left : n->right;
        return n ? &n->info : nullptr;
    }
    // Used by the tests to show how well the tree is balanced.
    int height() const { return height(root); }
    int size() const { return count; }
};
