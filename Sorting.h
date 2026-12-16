#pragma once
// Sorting.h: five hand-written sorting algorithms. Each takes a "less" function
// (less(x, y) is true when x must come before y), so the same code sorts ints,
// inventory stacks, and so on. All are templates, so they live in this header.
//
// DSA: sorting. Where each one is used:
//   - mergeSort (linked list): Inventory::sortBy() in items/Inventory.h.
//   - quickSort:               Inventory::findByName() sorts a copy before binary search.
//   - bubbleSort, selectionSort, insertionSort: not needed by the game itself. They are
//     here so tests/test_ds.cpp can check them and tests/benchmark.cpp can time all five
//     (results go to benchmarks.csv) and compare O(n^2) with O(n log n).
//
// Summary (n = number of items):
//   bubble     O(n^2)  best case O(n) if already sorted   stable
//   selection  O(n^2)  always                             not stable
//   insertion  O(n^2)  best case O(n) if nearly sorted    stable
//   quick      O(n log n) on average, O(n^2) worst case   not stable
//   merge      O(n log n) always                          stable
// "Stable" means items that compare equal keep their original order.
#include <vector>
#include <utility>
#include "LinkedList.h"

// Bubble sort: repeatedly swap neighbours that are in the wrong order. After each pass
// the largest remaining item has "bubbled" to the end, so `end` shrinks by one.
// If a whole pass makes no swap, the array is sorted and we stop early.
template <class T, class Less>
void bubbleSort(std::vector<T>& a, Less less) {
    for (size_t end = a.size(); end > 1; end--) {
        bool swapped = false;
        for (size_t i = 1; i < end; i++)
            if (less(a[i], a[i - 1])) { std::swap(a[i], a[i - 1]); swapped = true; }
        if (!swapped) break;
    }
}
// Selection sort: for each position i, find the smallest item in the rest of the
// array and swap it into place. Always does about n^2/2 comparisons, but only n swaps.
template <class T, class Less>
void selectionSort(std::vector<T>& a, Less less) {
    for (size_t i = 0; i + 1 < a.size(); i++) {
        size_t best = i;                                // index of the smallest item seen so far
        for (size_t j = i + 1; j < a.size(); j++) if (less(a[j], a[best])) best = j;
        std::swap(a[i], a[best]);
    }
}
// Insertion sort: keep the front part sorted. Take the next item v and shift larger
// items one step right until v fits, like sorting playing cards in your hand.
template <class T, class Less>
void insertionSort(std::vector<T>& a, Less less) {
    for (size_t i = 1; i < a.size(); i++) {
        T v = a[i];
        size_t j = i;
        while (j > 0 && less(v, a[j - 1])) { a[j] = a[j - 1]; j--; }    // shift right
        a[j] = v;
    }
}
// Quick sort with a middle pivot; recurses on the smaller half only.
// Idea: pick a pivot, move everything smaller to its left and everything larger to
// its right, then sort the two parts. Sorts a[lo..hi] (both ends included).
// Looping on the bigger half and recursing on the smaller one keeps the call
// depth at O(log n) even for unlucky input.
template <class T, class Less>
void quickSort(std::vector<T>& a, int lo, int hi, Less less) {
    while (lo < hi) {
        T pivot = a[lo + (hi - lo) / 2];                // middle element: good on already sorted data
        int i = lo, j = hi;
        while (i <= j) {                                // i walks right, j walks left
            while (less(a[i], pivot)) i++;              // skip items already on the correct side
            while (less(pivot, a[j])) j--;
            if (i <= j) std::swap(a[i++], a[j--]);      // both are on the wrong side: swap them
        }
        // Now a[lo..j] <= pivot <= a[i..hi]. Recurse on the smaller part, loop on the other.
        if (j - lo < hi - i) { quickSort(a, lo, j, less); lo = i; }
        else                 { quickSort(a, i, hi, less); hi = j; }
    }
}
// Convenience version: sorts the whole vector.
template <class T, class Less>
void quickSort(std::vector<T>& a, Less less) { if (!a.empty()) quickSort(a, 0, (int)a.size() - 1, less); }

// Merge sort on a linked list (stable, no random access needed).
// A list cannot be indexed quickly, which rules out quick sort, but merging only needs
// to walk forward, so merge sort fits a list well. It re-links the existing nodes
// instead of copying them, and needs no extra array.

// Merges two already sorted lists into one sorted list and returns its first node.
// O(a + b): each node is looked at once.
// `dummy` is a fake first node so the first real node needs no special case.
template <class T, class Less>
ListNode<T>* mergeLists(ListNode<T>* a, ListNode<T>* b, Less less) {
    ListNode<T> dummy{};
    ListNode<T>* tail = &dummy;                         // last node of the merged list so far
    while (a && b) {
        // Take from b only if it is strictly smaller. On a tie we take a, which keeps
        // equal items in their original order (this is what makes the sort stable).
        if (less(b->data, a->data)) { tail->next = b; b = b->next; }
        else                        { tail->next = a; a = a->next; }
        tail = tail->next;
    }
    tail->next = a ? a : b;                             // append whatever is left over
    return dummy.next;
}
// Sorts the list that starts at head and returns the new first node. O(n log n):
// the list is halved about log n times and each level of merging costs O(n).
// The caller must fix its tail pointer afterwards (LinkedList::relink does this).
template <class T, class Less>
ListNode<T>* mergeSort(ListNode<T>* head, Less less) {
    if (!head || !head->next) return head;              // 0 or 1 node: already sorted
    // Find the middle: fast moves two steps for every one step of slow.
    ListNode<T>*slow = head, *fast = head->next;
    while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
    ListNode<T>* second = slow->next;                   // second half starts after slow
    slow->next = nullptr;                               // cut the list in two
    return mergeLists(mergeSort(head, less), mergeSort(second, less), less);
}
// Array front end for the benchmark and the tests: copies the vector into a list,
// sorts it, and copies it back. The extra O(n) copying is part of what gets timed.
template <class T, class Less>
void mergeSort(std::vector<T>& a, Less less) {      // array front end, for benchmarks
    LinkedList<T> l;
    for (const T& v : a) l.pushBack(v);
    l.relink(mergeSort(l.head, less));
    size_t i = 0;
    for (ListNode<T>* n = l.head; n; n = n->next) a[i++] = n->data;
}
