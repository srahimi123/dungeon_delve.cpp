#ifndef DD_SKILL_TREE_H
#define DD_SKILL_TREE_H

#include <cstddef>

// A hand-written, unbalanced binary search tree of integer skill IDs.
// Duplicate keys are rejected. The tree owns every node it allocates.
class SkillTree {
public:
    using Visitor = void (*)(int skill, void* context);

    SkillTree() = default;
    ~SkillTree();
    SkillTree(const SkillTree&) = delete;
    SkillTree& operator=(const SkillTree&) = delete;

    bool insert(int skill);
    bool find(int skill) const;
    void traverseInOrderRecursive(Visitor visitor, void* context = nullptr) const;
    // Returns false only if its manually allocated traversal stack cannot be made.
    bool traverseInOrderIterative(Visitor visitor, void* context = nullptr) const;
    std::size_t size() const { return size_; }
    bool empty() const { return root_ == nullptr; }
    void clear();

private:
    struct Node {
        int value;
        Node* left;
        Node* right;
        explicit Node(int v) : value(v), left(nullptr), right(nullptr) {}
    };

    static void destroy(Node* node);
    static void traverseRecursive(const Node* node, Visitor visitor, void* context);

    Node* root_ = nullptr;
    std::size_t size_ = 0;
};

#endif
