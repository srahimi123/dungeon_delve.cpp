#ifndef DD_INVENTORY_LIST_H
#define DD_INVENTORY_LIST_H

#include <cstddef>

// A hand-written singly linked list of integer item IDs.
// The list owns every node it allocates.
class InventoryList {
public:
    using Visitor = void (*)(int item, void* context);

    InventoryList() = default;
    ~InventoryList();

    InventoryList(const InventoryList&) = delete;
    InventoryList& operator=(const InventoryList&) = delete;

    // Inserts at the head so insertion is O(1).
    void insert(int item);
    bool remove(int item);             // Removes the first matching item.
    bool find(int item) const;
    void traverse(Visitor visitor, void* context = nullptr) const;
    std::size_t size() const { return size_; }
    bool empty() const { return head_ == nullptr; }
    void clear();

private:
    struct Node {
        int value;
        Node* next;
        explicit Node(int v, Node* n) : value(v), next(n) {}
    };

    Node* head_ = nullptr;
    std::size_t size_ = 0;
};

#endif
