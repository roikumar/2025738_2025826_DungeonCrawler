#pragma once
// LinkedList.h: a hand-written singly linked list with a head and a tail pointer.
// Every node is allocated with new and freed with delete by this class, so the
// rest of the game never touches raw memory for its lists.
//
// DSA: singly linked list. Used by:
//   - World: enemies, chests and floorItems (the things on the current floor).
//   - Inventory: one node per item stack (see items/Inventory.h).
//   - buildRooms() in map/BSPTree.h: collects the rooms made by the BSP split.
//   - mergeSort() in Sorting.h: the sort works on these nodes directly.
//
// Why a list and not std::vector: items are added and removed all the time (picking
// up loot, killing enemies) and removal never has to shift other elements.
// The price is that reaching element i costs O(i), because we must walk the chain.

// One node of the chain: the stored value plus a pointer to the next node.
// The last node has next == nullptr.
template <class T>
struct ListNode { T data; ListNode* next; };

template <class T>
class LinkedList {
public:
    // head and tail are public so other code can walk the list with
    // "for (ListNode<T>* n = list.head; n; n = n->next)".
    // Only the list itself changes them; the sort calls relink() afterwards.
    ListNode<T>* head = nullptr;    // first node (nullptr when empty)
    ListNode<T>* tail = nullptr;    // last node, kept so pushBack is O(1)

    LinkedList() = default;
    // Copying is disabled: a copy would share the nodes and delete them twice.
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() { clear(); }

    // Adds v at the end. O(1) because we keep the tail pointer.
    void pushBack(const T& v) {
        ListNode<T>* n = new ListNode<T>{ v, nullptr };
        if (tail) tail->next = n; else head = n;    // empty list: the new node is also the head
        tail = n;
        count++;
    }
    // Unlinks and deletes every node for which match(data) is true. Returns how many
    // were removed. O(n): one pass over the list.
    // prev trails behind cur so we can bypass cur; next is saved before the delete.
    template <class Match>
    int removeIf(Match match) {
        int removed = 0;
        ListNode<T>* prev = nullptr;
        ListNode<T>* cur = head;
        while (cur) {
            ListNode<T>* next = cur->next;
            if (match(cur->data)) {
                if (prev) prev->next = next; else head = next;    // cur was the head
                if (cur == tail) tail = prev;                     // cur was the last node
                delete cur;
                count--; removed++;
            } else prev = cur;                                    // keep cur: prev moves on
            cur = next;
        }
        return removed;
    }
    // Returns the i-th element (0 = first). O(i): walks from the head.
    T& at(int i) const {                 // caller guarantees 0 <= i < size()
        ListNode<T>* n = head;
        while (i-- > 0) n = n->next;
        return n->data;
    }
    // A sort returns a new first node and leaves the old tail pointer wrong.
    // This repairs head and tail by walking to the end. O(n).
    void relink(ListNode<T>* newHead) {  // after nodes were re-ordered by a sort
        head = tail = newHead;
        while (tail && tail->next) tail = tail->next;
    }
    // Deletes every node. O(n). Safe to call on an empty list.
    void clear() {
        while (head) { ListNode<T>* n = head->next; delete head; head = n; }
        tail = nullptr; count = 0;
    }
    int size() const { return count; }              // O(1): we keep a counter
    bool empty() const { return count == 0; }
private:
    int count = 0;                                  // number of nodes
};
