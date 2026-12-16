#pragma once
// AVL.h: a hand-written self-balancing binary search tree (AVL tree).
//
// DSA: AVL tree. Used by Leaderboard in systems/Leaderboard.h to keep every score in
// order. forTop() gives the best scores for the leaderboard screen and forPreOrder()
// walks every entry so the leaderboard can write them to the scores file.
//
// Rule: for every node, the heights of its two subtrees differ by at most 1. After each
// insert we check this on the way back up and fix it with rotations. The height therefore
// stays O(log n), so insert is O(log n) even if scores arrive already sorted
// (a plain BST would turn into a chain and cost O(n); see BST.h).
// T must provide operator< (the Leaderboard compares score, then id).
template <class T>
class AVL {
    // height is the number of levels in the subtree that starts at this node (a leaf has 1).
    struct Node { T e; int height; Node *left, *right; };
    Node* root = nullptr;
    int count = 0;

    // Height of a subtree; an empty subtree counts as 0.
    static int h(const Node* n) { return n ? n->height : 0; }
    // Recomputes a node's height from its children. Call after the children change.
    static void update(Node* n) { n->height = 1 + (h(n->left) > h(n->right) ? h(n->left) : h(n->right)); }
    // Balance factor = left height - right height. Positive means leaning left.
    // An AVL tree keeps this between -1 and +1 at every node.
    static int balance(const Node* n) { return h(n->left) - h(n->right); }

    // Right rotation: y's left child x moves up and y becomes x's right child.
    // Used when a node leans too far left. Keeps the search-tree order. O(1).
    // Before: y has left child x (x has subtrees A and B) and right subtree C.
    // After:  x is the top, with left subtree A and right child y (y has B and C).
    // Only B changes parent; the order A < x < B < y < C stays valid.
    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right; x->right = y;
        update(y); update(x);       // y first: it is now below x
        return x;                   // x is the new root of this subtree
    }
    // Left rotation: the mirror image of rotateRight. Used when a node leans too far right.
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left; y->left = x;
        update(x); update(y);
        return y;
    }
    // Inserts e below n and returns the (possibly new) root of that subtree. O(log n).
    // Recursion goes down to the empty spot; on the way back up we update heights and
    // rotate if a node became unbalanced (balance +2 or -2).
    static Node* insert(Node* n, const T& e) {
        if (!n) return new Node{ e, 1, nullptr, nullptr };
        if (e < n->e) n->left = insert(n->left, e);
        else          n->right = insert(n->right, e);    // equal items go right
        update(n);
        int b = balance(n);
        if (b > 1) {                                                    // too heavy on the left
            if (!(e < n->left->e)) n->left = rotateLeft(n->left);       // left-right
            return rotateRight(n);                                      // (else left-left: one rotation)
        }
        if (b < -1) {                                                   // too heavy on the right
            if (e < n->right->e) n->right = rotateRight(n->right);      // right-left
            return rotateLeft(n);                                       // (else right-right: one rotation)
        }
        return n;
    }
    // Visits items from largest to smallest (right subtree, node, left subtree) and
    // stops after `limit` items. O(log n + limit).
    // shown is passed by reference so all recursive calls share one counter.
    template <class F>
    static void reverseInOrder(const Node* n, int& shown, int limit, F& f) {
        if (!n || shown >= limit) return;
        reverseInOrder(n->right, shown, limit, f);                      // largest first
        if (shown < limit) { f(n->e); shown++; }                        // re-check: the right side may have used up the limit
        reverseInOrder(n->left, shown, limit, f);
    }
    // Visits the node first, then its left and right subtrees (pre-order). O(n).
    // Every item is visited exactly once; the order only matters for the file layout,
    // because loading inserts the items again and insert() rebalances as needed.
    template <class F>
    static void preOrder(const Node* n, F& f) {
        if (!n) return;
        f(n->e);
        preOrder(n->left, f);
        preOrder(n->right, f);
    }
    // Deletes every node (children first, then the node itself). O(n).
    static void destroy(Node* n) { if (n) { destroy(n->left); destroy(n->right); delete n; } }
public:
    AVL() = default;
    // Copying is disabled so two trees never own (and delete) the same nodes.
    AVL(const AVL&) = delete;
    AVL& operator=(const AVL&) = delete;
    ~AVL() { destroy(root); }

    void insert(const T& e) { root = insert(root, e); count++; }   // O(log n)
    // Calls f(item) for the `limit` largest items, best first (the leaderboard).
    template <class F> void forTop(int limit, F f) const { int shown = 0; reverseInOrder(root, shown, limit, f); }
    // Calls f(item) for every item in pre-order (used when saving to a file).
    template <class F> void forPreOrder(F f) const { preOrder(root, f); }
    void clear() { destroy(root); root = nullptr; count = 0; }     // O(n)
    int height() const { return h(root); }                         // O(1): heights are stored in the nodes
    int size() const { return count; }
};
