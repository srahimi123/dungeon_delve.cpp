#include "structures/SkillTree.h"

#include <new>

SkillTree::~SkillTree() { clear(); }

bool SkillTree::insert(int skill)
{
    Node** link = &root_;
    while (*link != nullptr) {
        if (skill == (*link)->value) return false;
        link = (skill < (*link)->value) ? &((*link)->left) : &((*link)->right);
    }
    *link = new Node(skill);
    ++size_;
    return true;
}

bool SkillTree::find(int skill) const
{
    const Node* current = root_;
    while (current != nullptr) {
        if (skill == current->value) return true;
        current = (skill < current->value) ? current->left : current->right;
    }
    return false;
}

void SkillTree::traverseRecursive(const Node* node, Visitor visitor, void* context)
{
    if (node == nullptr || visitor == nullptr) return;
    traverseRecursive(node->left, visitor, context);
    visitor(node->value, context);
    traverseRecursive(node->right, visitor, context);
}

void SkillTree::traverseInOrderRecursive(Visitor visitor, void* context) const
{
    traverseRecursive(root_, visitor, context);
}

bool SkillTree::traverseInOrderIterative(Visitor visitor, void* context) const
{
    if (visitor == nullptr || root_ == nullptr) return true;

    // At most size_ tree nodes can be waiting on the explicit traversal stack.
    const Node** stack = new (std::nothrow) const Node*[size_];
    if (stack == nullptr) return false;

    std::size_t top = 0;
    const Node* current = root_;
    while (current != nullptr || top > 0) {
        while (current != nullptr) {
            stack[top++] = current;
            current = current->left;
        }
        current = stack[--top];
        visitor(current->value, context);
        current = current->right;
    }
    delete[] stack;
    return true;
}

void SkillTree::destroy(Node* node)
{
    // Repeated right rotations turn the tree into a right-only chain; deleting
    // each root then frees every node without recursion or an auxiliary container.
    while (node != nullptr) {
        if (node->left != nullptr) {
            Node* left = node->left;
            node->left = left->right;
            left->right = node;
            node = left;
        } else {
            Node* next = node->right;
            delete node;
            node = next;
        }
    }
}

void SkillTree::clear()
{
    destroy(root_);
    root_ = nullptr;
    size_ = 0;
}
