#include "structures/ActionStack.h"

ActionStack::~ActionStack() { clear(); }

void ActionStack::push(int action)
{
    top_ = new Node(action, top_);
    ++size_;
}

bool ActionStack::pop(int& action)
{
    if (top_ == nullptr) return false;
    Node* old = top_;
    action = old->value;
    top_ = old->next;
    delete old;
    --size_;
    return true;
}

std::size_t ActionStack::undoLastN(std::size_t count, UndoHandler handler,
                                   void* context)
{
    std::size_t undone = 0;
    int action = 0;
    while (undone < count && pop(action)) {
        if (handler != nullptr) handler(action, context);
        ++undone;
    }
    return undone;
}

void ActionStack::clear()
{
    int ignored = 0;
    while (pop(ignored)) {}
}
