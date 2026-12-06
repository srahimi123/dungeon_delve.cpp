#include "structures/TurnQueue.h"

TurnQueue::~TurnQueue() { clear(); }

void TurnQueue::enqueue(int combatant)
{
    Node* node = new Node(combatant);
    if (back_ == nullptr) front_ = back_ = node;
    else {
        back_->next = node;
        back_ = node;
    }
    ++size_;
}

bool TurnQueue::dequeue(int& combatant)
{
    if (front_ == nullptr) return false;
    Node* old = front_;
    combatant = old->value;
    front_ = old->next;
    if (front_ == nullptr) back_ = nullptr;
    delete old;
    --size_;
    return true;
}

void TurnQueue::clear()
{
    int ignored = 0;
    while (dequeue(ignored)) {}
}
