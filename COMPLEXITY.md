# Build Sprint 06 — Complexity Report

**Structures:** `InventoryList`, `ActionStack`, `TurnQueue`, and `SkillTree`.

## Predicted complexity

`n` is the number of stored nodes. `h` is the height of the unbalanced BST. The SkillTree average-case entries assume reasonably distributed insertion order; sorted insertion creates a chain with `h = n`.

| Structure | Operation | Predicted Big-O | Notes |
|---|---|---:|---|
| InventoryList | insert | O(1) | Inserts at the head. |
| InventoryList | remove | O(n) | Searches for the first matching ID. |
| InventoryList | find | O(n) | Linear scan. |
| InventoryList | traverse | O(n) | Visits each node once. |
| InventoryList | clear/destructor | O(n) | Deletes every node. |
| ActionStack | push | O(1) | Allocates and links one new top node. |
| ActionStack | pop | O(1) | Removes the top node. |
| ActionStack | undoLastN(k) | O(min(k,n)) | Pops at most `k` nodes. |
| ActionStack | clear/destructor | O(n) | Pops every node. |
| TurnQueue | enqueue | O(1) | Tail pointer avoids a scan. |
| TurnQueue | dequeue | O(1) | Removes the head node. |
| TurnQueue | clear/destructor | O(n) | Dequeues every node. |
| SkillTree | insert | O(log n) average, O(n) worst | Ordinary unbalanced BST. |
| SkillTree | find | O(log n) average, O(n) worst | Depends on tree height. |
| SkillTree | recursive in-order | O(n) time, O(h) call stack | Visits every node once. |
| SkillTree | iterative in-order | O(n) time, O(h) auxiliary memory | Hand-written dynamically allocated pointer stack. |
| SkillTree | clear/destructor | O(n) time, O(1) auxiliary memory | Rotates nodes to avoid recursive destruction of a degenerate tree. |

## Measured timings

**Run instructions:** configure and build the `course-release` preset, then run `./build/course-release/structures_benchmark`. The benchmark uses `std::chrono::steady_clock`; it measures operations on this machine and reports milliseconds. Insert/push/enqueue values are average time per inserted item. `pop/item` and `dequeue/item` are average time per removed item. `undo-100` is the total time to undo up to 100 actions. Traversal values are the time for one complete traversal. The benchmark's setup work is outside the timed region for find, remove, pop, dequeue, undo, and traversal.

| Operation | Predicted | n=1k | n=10k | n=100k |
|---|---:|---:|---:|---:|
| InventoryList::insert (per item) | O(1) | 0.000023 ms | 0.000018 ms | 0.000019 ms |
| InventoryList::find (tail hit) | O(n) | 0.001442 ms | 0.016299 ms | 0.240890 ms |
| InventoryList::remove (tail hit) | O(n) | 0.001660 ms | 0.019971 ms | 0.233018 ms |
| InventoryList::traverse | O(n) | 0.001842 ms | 0.019751 ms | 0.298604 ms |
| InventoryList::clear | O(n) | 0.007284 ms | 0.071714 ms | 0.764327 ms |
| ActionStack::push (per item) | O(1) | 0.000008 ms | 0.000008 ms | 0.000009 ms |
| ActionStack::pop (per item) | O(1) | 0.000008 ms | 0.000008 ms | 0.000010 ms |
| ActionStack::undoLastN(100) | O(1) for fixed 100; O(k) generally | 0.000911 ms | 0.000830 ms | 0.001497 ms |
| ActionStack::clear | O(n) | 0.007581 ms | 0.071782 ms | 0.826178 ms |
| TurnQueue::enqueue (per item) | O(1) | 0.000007 ms | 0.000007 ms | 0.000008 ms |
| TurnQueue::dequeue (per item) | O(1) | 0.000008 ms | 0.000018 ms | 0.000009 ms |
| TurnQueue::clear | O(n) | 0.007317 ms | 0.074717 ms | 0.963286 ms |
| SkillTree::insert (random order, per item) | O(log n) average | 0.000052 ms | 0.000084 ms | 0.000173 ms |
| SkillTree::find (random tree) | O(log n) average | 0.000013 ms | 0.000019 ms | 0.000031 ms |
| SkillTree::in-order recursive | O(n) | 0.003743 ms | 0.090998 ms | 1.934049 ms |
| SkillTree::in-order iterative | O(n) | 0.004013 ms | 0.094456 ms | 1.918727 ms |
| SkillTree::clear | O(n) | 0.017602 ms | 0.186882 ms | 5.068241 ms |
| SkillTree::insert (sorted order, per item) | O(n) worst | 0.002501 ms | 0.019523 ms | 0.227840 ms |
| SkillTree::find (last key in sorted tree) | O(n) worst | 0.002042 ms | 0.016544 ms | 0.244451 ms |
## Measurement versus prediction

The constant-time operations were not perfectly flat at every size. `InventoryList::insert`, `ActionStack::push/pop`, and `TurnQueue::enqueue/dequeue` show small timing changes that do not represent a change in algorithmic complexity. Each operation performs a small fixed amount of pointer work, so allocator cost (for insertion/enqueue/push), CPU scheduling, cache state, and timer noise are a large fraction of the measured time. The dequeue result at 10,000 is higher than the 1,000 and 100,000 results; this is measurement noise rather than an algorithmic change because dequeue only updates the head pointer and deletes one node.

`ActionStack::undoLastN(100)` stays near one microsecond at all three sizes. That agrees with O(1) when the requested count is fixed at 100. The general operation is O(k), where k is the number actually undone, so the cost would grow if the requested undo count grew with n. The O(n) clear operations grow with the number of nodes freed. `SkillTree::clear` rises more sharply at 100,000 nodes (5.068 ms versus 0.187 ms at 10,000); freeing a large number of separately allocated tree nodes makes allocator and memory-cache costs visible in addition to the linear node visits. The linked-list find/remove/traverse measurements also increase as n increases; the exact ratios vary because pointer chasing has cache effects and each node is separately allocated.

The random-order `SkillTree` insertion-per-item and find measurements increase more slowly than the linear scans, consistent with an average tree height closer to logarithmic than linear. They are not exact powers of log n because the benchmark uses one deterministic shuffled insertion order and the tree is not self-balancing. Both in-order traversals visit every node, so their time increases with n as predicted. At 1,000 nodes iterative traversal is slightly slower than recursive traversal, while at 100,000 they are nearly equal; the iterative version allocates and frees its explicit pointer stack, while recursion uses the program call stack. That extra allocation can outweigh the call overhead for smaller trees.

The strongest worst-case result is the sorted `SkillTree`. With ascending insertion, the tree degenerates into a right chain. Average time per insertion rises from 0.002501 ms to 0.019523 ms to 0.227840 ms as n grows by factors of ten, and searching for the last key rises from 0.002042 ms to 0.016544 ms to 0.244451 ms. These near-tenfold increases support the predicted O(n) per-insert worst case and O(n) find worst case. This is why an ordinary BST does not guarantee O(log n); balancing is needed for that guarantee.

## Measurement notes

- Build in **Release** mode; Debug and sanitizer instrumentation distort timing.
- The `SkillTree*` benchmark is the sorted-insertion worst-case comparison.
- `clear` measurements start with an already populated structure; construction is outside the timed region.
- The structures use manually allocated linked/tree nodes. The benchmark executable is also run under the sanitizer through the debug preset to check ownership and cleanup.
- Timings are machine-specific observations, not guarantees about all hardware.
