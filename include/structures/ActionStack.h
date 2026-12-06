#ifndef DD_ACTION_STACK_H
#define DD_ACTION_STACK_H

#include <cstddef>

// A hand-written linked stack of combat action IDs. It owns its nodes.
class ActionStack {
public:
    ActionStack() = default;
    ~ActionStack();
    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;

    void push(int action);
    bool pop(int& action);
    // Calls handler for each action, newest first, then removes it from the stack.
    // A null handler still discards the actions. Returns the number processed.
    using UndoHandler = void (*)(int action, void* context);
    std::size_t undoLastN(std::size_t count, UndoHandler handler = nullptr,
                          void* context = nullptr);
    bool empty() const { return top_ == nullptr; }
    std::size_t size() const { return size_; }
    void clear();

private:
    struct Node {
        int value;
        Node* next;
        explicit Node(int v, Node* n) : value(v), next(n) {}
    };
    Node* top_ = nullptr;
    std::size_t size_ = 0;
};

#endif
