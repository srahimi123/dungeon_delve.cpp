#include "structures/InventoryList.h"
#include "structures/ActionStack.h"
#include "structures/TurnQueue.h"
#include "structures/SkillTree.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::duration<double, std::milli>;

static volatile long long sink = 0;
static void consume(int value, void*) { sink = sink + value; }

template<class Function>
double time_ms(Function function)
{
    const auto start = Clock::now();
    function();
    return Milliseconds(Clock::now() - start).count();
}

static std::vector<int> shuffled_values(int n)
{
    std::vector<int> values(static_cast<std::size_t>(n));
    std::iota(values.begin(), values.end(), 1);
    std::mt19937 generator(20261206u);
    std::shuffle(values.begin(), values.end(), generator);
    return values;
}

static void benchmark_size(int n)
{
    constexpr int LOOKUP_REPEATS = 100;
    constexpr int REMOVE_REPEATS = 12;
    constexpr int WALK_REPEATS = 8;
    const auto values = shuffled_values(n);

    // InventoryList: insertion is at head; find/remove target the oldest (tail) node.
    InventoryList inventory;
    const double inv_insert = time_ms([&] { for (int i = 0; i < n; ++i) inventory.insert(i); }) / n;
    const double inv_find = time_ms([&] {
        for (int r = 0; r < LOOKUP_REPEATS; ++r) if (inventory.find(0)) sink = sink + 1;
    }) / LOOKUP_REPEATS;
    double inv_remove = 0.0;
    for (int r = 0; r < REMOVE_REPEATS; ++r) {
        InventoryList sample;
        for (int i = 0; i < n; ++i) sample.insert(i);
        inv_remove += time_ms([&] { if (!sample.remove(0)) sink = sink + 1; });
    }
    inv_remove /= REMOVE_REPEATS;
    const double inv_traverse = time_ms([&] {
        for (int r = 0; r < WALK_REPEATS; ++r) inventory.traverse(consume);
    }) / WALK_REPEATS;
    InventoryList inventory_clear_sample;
    for (int i = 0; i < n; ++i) inventory_clear_sample.insert(i);
    const double inv_clear = time_ms([&] { inventory_clear_sample.clear(); });

    // ActionStack: push/pop are O(1); undo measures a fixed batch of up to 100 pops.
    ActionStack actions;
    const double stack_push = time_ms([&] { for (int i = 0; i < n; ++i) actions.push(i); }) / n;
    ActionStack pop_sample;
    for (int i = 0; i < n; ++i) pop_sample.push(i);
    const double stack_pop = time_ms([&] {
        for (int i = 0; i < n; ++i) { int v; pop_sample.pop(v); sink = sink + v; }
    }) / n;
    ActionStack undo_sample;
    for (int i = 0; i < n; ++i) undo_sample.push(i);
    const double stack_undo = time_ms([&] {
        sink = sink + static_cast<long long>(undo_sample.undoLastN(100));
    });
    ActionStack stack_clear_sample;
    for (int i = 0; i < n; ++i) stack_clear_sample.push(i);
    const double stack_clear = time_ms([&] { stack_clear_sample.clear(); });

    // TurnQueue: enqueue/dequeue are O(1) with front and back pointers.
    TurnQueue turns;
    const double queue_enqueue = time_ms([&] { for (int i = 0; i < n; ++i) turns.enqueue(i); }) / n;
    TurnQueue dequeue_sample;
    for (int i = 0; i < n; ++i) dequeue_sample.enqueue(i);
    const double queue_dequeue = time_ms([&] {
        for (int i = 0; i < n; ++i) { int v; dequeue_sample.dequeue(v); sink = sink + v; }
    }) / n;
    TurnQueue queue_clear_sample;
    for (int i = 0; i < n; ++i) queue_clear_sample.enqueue(i);
    const double queue_clear = time_ms([&] { queue_clear_sample.clear(); });

    // SkillTree: random insertion order produces a typical, non-degenerate tree.
    SkillTree skills;
    const double tree_insert = time_ms([&] { for (int value : values) skills.insert(value); }) / n;
    const double tree_find = time_ms([&] {
        for (int r = 0; r < LOOKUP_REPEATS; ++r) if (skills.find(n / 2)) sink = sink + 1;
    }) / LOOKUP_REPEATS;
    const double tree_recursive = time_ms([&] {
        for (int r = 0; r < WALK_REPEATS; ++r) skills.traverseInOrderRecursive(consume);
    }) / WALK_REPEATS;
    const double tree_iterative = time_ms([&] {
        for (int r = 0; r < WALK_REPEATS; ++r) skills.traverseInOrderIterative(consume);
    }) / WALK_REPEATS;

    // Sorted insertion is deliberately measured separately: this is the BST worst case.
    SkillTree sorted;
    const double sorted_insert = time_ms([&] { for (int i = 0; i < n; ++i) sorted.insert(i); }) / n;
    const double sorted_find = time_ms([&] {
        for (int r = 0; r < LOOKUP_REPEATS; ++r) if (sorted.find(n - 1)) sink = sink + 1;
    }) / LOOKUP_REPEATS;
    SkillTree tree_clear_sample;
    for (int value : values) tree_clear_sample.insert(value);
    const double tree_clear = time_ms([&] { tree_clear_sample.clear(); });

    std::printf("\nN=%d (milliseconds; insert/push/enqueue are average per item)\n", n);
    std::printf("InventoryList insert/item %.6f | find-tail %.6f | remove-tail %.6f | traverse %.6f | clear %.6f\n",
                inv_insert, inv_find, inv_remove, inv_traverse, inv_clear);
    std::printf("ActionStack   push/item %.6f | pop/item %.6f | undo-100 %.6f | clear %.6f\n",
                stack_push, stack_pop, stack_undo, stack_clear);
    std::printf("TurnQueue     enqueue/item %.6f | dequeue/item %.6f | clear %.6f\n",
                queue_enqueue, queue_dequeue, queue_clear);
    std::printf("SkillTree     insert-random/item %.6f | find-random %.6f | inorder-rec %.6f | inorder-iter %.6f | clear %.6f\n",
                tree_insert, tree_find, tree_recursive, tree_iterative, tree_clear);
    std::printf("SkillTree*    insert-sorted/item %.6f | find-last-sorted %.6f\n",
                sorted_insert, sorted_find);
}

int main()
{
    std::printf("Build Sprint 06 benchmark (Release build recommended)\n");
    std::printf("Times are measured on this machine; small values vary by hardware/load.\n");
    benchmark_size(1000);
    benchmark_size(10000);
    benchmark_size(100000);
    std::printf("\nBenchmark sink: %lld\n", sink);
}
