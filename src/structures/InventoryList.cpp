#include "structures/InventoryList.h"

InventoryList::~InventoryList() { clear(); }

void InventoryList::insert(int item)
{
    head_ = new Node(item, head_);
    ++size_;
}

bool InventoryList::remove(int item)
{
    Node* previous = nullptr;
    Node* current = head_;
    while (current != nullptr) {
        if (current->value == item) {
            if (previous == nullptr) head_ = current->next;
            else previous->next = current->next;
            delete current;
            --size_;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

bool InventoryList::find(int item) const
{
    for (Node* current = head_; current != nullptr; current = current->next)
        if (current->value == item) return true;
    return false;
}

void InventoryList::traverse(Visitor visitor, void* context) const
{
    if (visitor == nullptr) return;
    for (Node* current = head_; current != nullptr; current = current->next)
        visitor(current->value, context);
}

void InventoryList::clear()
{
    while (head_ != nullptr) {
        Node* old = head_;
        head_ = head_->next;
        delete old;
    }
    size_ = 0;
}
