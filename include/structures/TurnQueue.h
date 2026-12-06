#ifndef DD_TURN_QUEUE_H
#define DD_TURN_QUEUE_H

#include <cstddef>

// A hand-written FIFO queue of combatant IDs. It owns its nodes.
class TurnQueue {
public:
    TurnQueue() = default;
    ~TurnQueue();
    TurnQueue(const TurnQueue&) = delete;
    TurnQueue& operator=(const TurnQueue&) = delete;

    void enqueue(int combatant);
    bool dequeue(int& combatant);
    bool empty() const { return front_ == nullptr; }
    std::size_t size() const { return size_; }
    void clear();

private:
    struct Node {
        int value;
        Node* next;
        explicit Node(int v) : value(v), next(nullptr) {}
    };
    Node* front_ = nullptr;
    Node* back_ = nullptr;
    std::size_t size_ = 0;
};

#endif
