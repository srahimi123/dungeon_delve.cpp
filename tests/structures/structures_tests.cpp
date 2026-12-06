#include "structures/InventoryList.h"
#include "structures/ActionStack.h"
#include "structures/TurnQueue.h"
#include "structures/SkillTree.h"

#include <cstdio>

namespace {
int failures = 0;
void check(bool ok, const char* message)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", message);
    if (!ok) ++failures;
}
void sum_value(int value, void* context)
{
    *static_cast<long long*>(context) += value;
}
void record_undo(int action, void* context)
{
    *static_cast<long long*>(context) = *static_cast<long long*>(context) * 10 + action;
}
struct OrderCheck {
    int previous = 0;
    int count = 0;
    bool sorted = true;
};
void check_order(int value, void* context)
{
    auto& result = *static_cast<OrderCheck*>(context);
    if (result.count > 0 && value <= result.previous) result.sorted = false;
    result.previous = value;
    ++result.count;
}
}

int main()
{
    std::printf("Build Sprint 06 structure tests\n");

    {
        InventoryList list;
        list.insert(10); list.insert(20); list.insert(30);
        check(list.size() == 3, "InventoryList insert and size");
        check(list.find(20) && !list.find(99), "InventoryList find present and missing values");
        check(list.remove(20) && !list.remove(20), "InventoryList removes one matching value");
        long long sum = 0;
        list.traverse(sum_value, &sum);
        check(sum == 40 && list.size() == 2, "InventoryList traverses remaining nodes");
        list.clear();
        check(list.empty(), "InventoryList clear releases all nodes");
    }

    {
        ActionStack stack;
        int value = -1;
        stack.push(1); stack.push(2); stack.push(3);
        check(stack.pop(value) && value == 3, "ActionStack is last-in, first-out");
        stack.push(3);
        long long undo_order = 0;
        check(stack.undoLastN(5, record_undo, &undo_order) == 3 && stack.empty(),
              "ActionStack undoLastN stops safely at empty");
        check(undo_order == 321, "ActionStack invokes undo handler newest action first");
        check(!stack.pop(value), "ActionStack pop on empty is safe");
    }

    {
        TurnQueue queue;
        int value = -1;
        queue.enqueue(11); queue.enqueue(22); queue.enqueue(33);
        check(queue.dequeue(value) && value == 11, "TurnQueue is first-in, first-out");
        check(queue.dequeue(value) && value == 22, "TurnQueue preserves initiative order");
        check(queue.dequeue(value) && value == 33 && queue.empty(), "TurnQueue handles final node");
        check(!queue.dequeue(value), "TurnQueue dequeue on empty is safe");
    }

    {
        SkillTree tree;
        tree.insert(8); tree.insert(3); tree.insert(10); tree.insert(1); tree.insert(6);
        check(tree.size() == 5 && !tree.insert(6), "SkillTree inserts and rejects duplicates");
        check(tree.find(1) && tree.find(10) && !tree.find(7), "SkillTree finds present and missing keys");
        long long recursive_sum = 0, iterative_sum = 0;
        OrderCheck recursive_order, iterative_order;
        tree.traverseInOrderRecursive(sum_value, &recursive_sum);
        tree.traverseInOrderRecursive(check_order, &recursive_order);
        check(tree.traverseInOrderIterative(sum_value, &iterative_sum), "SkillTree iterative traversal completes");
        check(tree.traverseInOrderIterative(check_order, &iterative_order), "SkillTree iterative order traversal completes");
        check(recursive_sum == 28 && recursive_sum == iterative_sum,
              "SkillTree recursive and iterative traversals visit the same values");
        check(recursive_order.sorted && iterative_order.sorted &&
              recursive_order.count == 5 && iterative_order.count == 5,
              "SkillTree both in-order traversals produce ascending keys");
        tree.clear();
        check(tree.empty() && tree.size() == 0, "SkillTree clear releases all nodes");
    }

    {
        // Exercise deep, sorted insertion and destruction without recursive cleanup.
        SkillTree sorted;
        for (int i = 0; i < 20000; ++i) sorted.insert(i);
        check(sorted.find(19999) && sorted.size() == 20000,
              "SkillTree handles a large degenerate tree");
        long long sum = 0;
        check(sorted.traverseInOrderIterative(sum_value, &sum) && sum > 0,
              "SkillTree iterative traversal handles a deep tree");
    }

    std::printf("\n%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
