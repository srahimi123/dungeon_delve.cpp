# Ownership Audit — Analysis

## 1. Dangling reference

**What the sanitizer said:** In the original program, AddressSanitizer reported a `stack-use-after-return` when the program tried to read the strongest rune.

**What was actually wrong:** `strongest_rune()` returned a reference to its local `snapshot` variable, which was destroyed when the function returned. I fixed this by returning a non-owning reference to the rune owned by the satchel.

## 2. Double delete

**What the sanitizer said:** The original program can report a double-free / attempting to free an already freed allocation when the same rune is deleted twice.

**What was actually wrong:** The program deleted Gale through `gale` and then tried to delete the same rune again in the cleanup loop. I removed the manual deletion and let the satchel's `std::unique_ptr` objects manage cleanup.

## 3. Memory leak

**What the sanitizer said:** With leak detection enabled, AddressSanitizer can report a direct leak for the allocation made for the spare rune.

**What was actually wrong:** The spare rune was allocated but never deleted or transferred to an owner. I changed it to a `std::unique_ptr`, which releases the rune automatically when the local pointer goes out of scope.

## Ownership decisions

- The satchel owns its runes through `std::unique_ptr`.
- The reference returned by `strongest_rune()` is non-owning; the satchel keeps the rune alive.
- The pointer passed to `spend_rune()` is non-owning; that function does not delete the rune.
- The `gale` pointer is non-owning and is not used to delete the rune.
- No `std::shared_ptr` is needed because this program does not require shared ownership.
