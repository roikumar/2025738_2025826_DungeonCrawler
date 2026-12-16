#pragma once
// Inventory.h: the player's pack. It holds up to 20 item stacks and supports adding,
// removing, counting, sorting and searching by name.
//
// DSA: singly linked list (LinkedList<ItemStack>, one node per stack), plus
//   - merge sort on the list for sortBy() (stable: equal items keep their order),
//   - quick sort + binary search on an array copy for findByName().
// The pack is small (at most 20 nodes), so the O(n) list scans below are cheap.
// Used by Player::inv, Actions (use, drop, shoot), Combat::give and the inventory screens.
#include <algorithm>
#include <vector>
#include "ItemDatabase.h"
#include "../ds/LinkedList.h"
#include "../ds/Sorting.h"

// The ways the player can order the pack (keys on the inventory screen).
enum SortKey { BY_NAME, BY_VALUE, BY_TYPE };

// The three "less" functions below are passed to the sorting algorithms.
// They look both items up in the item database and compare one property.
inline bool lessByName(const ItemStack& a, const ItemStack& b) {
    return items().find(a.itemId)->name < items().find(b.itemId)->name;
}
inline bool lessByValue(const ItemStack& a, const ItemStack& b) {     // most valuable first
    return items().find(a.itemId)->value > items().find(b.itemId)->value;
}
// Groups items by type (the ItemType enum order); items of the same type are sorted by name.
inline bool lessByType(const ItemStack& a, const ItemStack& b) {
    const ItemInfo *x = items().find(a.itemId), *y = items().find(b.itemId);
    return x->type != y->type ? x->type < y->type : x->name < y->name;
}

class Inventory {
    LinkedList<ItemStack> list;       // one node per stack
public:
    static const int MAX_SLOTS = 20;  // the pack can hold at most 20 different stacks

    // Adds as much as fits; returns how many were NOT taken (0 = all taken).
    // Stackable items first top up existing stacks, then new stacks are started
    // while there is a free slot. O(n) in the number of stacks.
    int add(int itemId, int qty) {
        const ItemInfo* info = items().find(itemId);
        if (!info) return qty;                          // unknown item: take nothing
        if (info->maxStack > 1)
            for (ListNode<ItemStack>* n = list.head; n && qty > 0; n = n->next)
                if (n->data.itemId == itemId) {
                    int take = std::min(qty, info->maxStack - n->data.qty);    // room left in this stack
                    n->data.qty += take; qty -= take;
                }
        while (qty > 0 && list.size() < MAX_SLOTS) {    // start new stacks while slots are free
            int take = std::min(qty, info->maxStack);
            list.pushBack({ itemId, take }); qty -= take;
        }
        return qty;
    }
    // Removes qty of an item; false (and nothing changes) if we hold fewer.
    // The amount may be spread over several stacks. Emptied stacks are deleted afterwards. O(n).
    bool remove(int itemId, int qty) {
        if (count(itemId) < qty) return false;
        for (ListNode<ItemStack>* n = list.head; n && qty > 0; n = n->next)
            if (n->data.itemId == itemId) {
                int take = std::min(qty, n->data.qty);
                n->data.qty -= take; qty -= take;
            }
        list.removeIf([](const ItemStack& s) { return s.qty == 0; });
        return true;
    }
    // Walks to the i-th stack (0 = first) and empties it; removeIf then deletes the node.
    // Out-of-range i does nothing. O(n).
    void removeSlot(int i) {                       // removes the whole stack
        ListNode<ItemStack>* target = list.head;
        while (i-- > 0 && target) target = target->next;
        if (!target) return;
        target->data.qty = 0;
        list.removeIf([](const ItemStack& s) { return s.qty == 0; });
    }
    // First stack that holds this item, or nullptr. O(n). Not called by the game at the moment.
    ListNode<ItemStack>* findById(int itemId) const {      // linear search
        for (ListNode<ItemStack>* n = list.head; n; n = n->next)
            if (n->data.itemId == itemId) return n;
        return nullptr;
    }
    // Total quantity of an item over all its stacks. O(n).
    int count(int itemId) const {
        int total = 0;
        for (ListNode<ItemStack>* n = list.head; n; n = n->next)
            if (n->data.itemId == itemId) total += n->data.qty;
        return total;
    }
    // Re-orders the pack. Merge sort on the list: O(n log n), stable, no copying.
    // mergeSort returns the new first node; relink repairs head and tail.
    void sortBy(SortKey k) {
        bool (*less)(const ItemStack&, const ItemStack&) =
            k == BY_NAME ? lessByName : k == BY_VALUE ? lessByValue : lessByType;
        list.relink(mergeSort(list.head, less));
    }
    // Copies the stacks into a vector (the list itself is untouched). O(n).
    std::vector<ItemStack> toArray() const {
        std::vector<ItemStack> v;
        for (ListNode<ItemStack>* n = list.head; n; n = n->next) v.push_back(n->data);
        return v;
    }
    // Binary search on a copy sorted by name. Returns the item id or NO_ITEM.
    // Sorting the copy costs O(n log n); each binary search step then halves the
    // range [lo, hi], so the search itself is O(log n). The real pack is not reordered.
    // Only the tests call this at the moment.
    int findByName(const std::string& name) const {
        std::vector<ItemStack> v = toArray();
        quickSort(v, lessByName);
        int lo = 0, hi = (int)v.size() - 1;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            const std::string& m = items().find(v[mid].itemId)->name;
            if (m == name) return v[mid].itemId;
            if (m < name) lo = mid + 1; else hi = mid - 1;     // keep the half that could hold name
        }
        return NO_ITEM;
    }
    // The i-th stack (0 = first). O(i). The caller keeps 0 <= i < slots().
    const ItemStack& slot(int i) const { return list.at(i); }
    int slots() const { return list.size(); }           // number of stacks in use
    void clear() { list.clear(); }
};
