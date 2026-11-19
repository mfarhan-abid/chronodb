# 05 — Testing Plan — ChronoDB

Tests use our own `tests/TestFramework.h` (CHECK / CHECK_EQ / TEST macros) and run through CTest. Claude Code may write the framework and one example test per file; the module owner writes the rest and Claude Code reviews them.

## 1. Levels
- **Unit**: each structure alone (DynamicArray, Stack, NodePool, AVL, HashTable, VersionTable, ChangeLog, Diff).
- **Integration**: through the `ChronoDB` facade (hash and tree consistency, transactions, rollback).
- **End-to-end**: through `CommandParser` with `std::istringstream`/`std::ostringstream`, comparing printed output; plus `RUN demo/student_marks.txt`.
- **Performance**: `bench/benchmark.cpp` (Release build).
- **Memory**: leak checker on `chronodb_tests` and on a demo run.

## 2. Mapping to acceptance criteria
| AC | Test file | Test names (suggested) | Owner |
|---|---|---|---|
| T-01 | test_dynamic_array.cpp | push_back_then_index, million_push_backs, copy_then_modify_copy | Shivam |
| T-02 | test_stack.cpp | lifo_order, push_pop_until_empty | Farhan |
| AC-01 | test_avl.cpp | set_then_get, update_overwrites_in_new_version | Hamza |
| AC-02 | test_persistence.cpp | old_version_reads_old_value, v0_is_empty | Hamza |
| AC-03 | test_persistence.cpp | old_versions_unchanged_after_100k_updates | Hamza (most important test) |
| AC-04 | test_avl.cpp | delete_then_get_nil, delete_keeps_history, delete_then_readd | Hamza |
| AC-05 | test_range.cpp | range_sorted, range_lo_gt_hi_empty, range_skips_tombstones, range_at_old_version | Hamza |
| AC-06 | test_diff.cpp | diff_same_version_empty, diff_add_remove_change, diff_after_rotations, diff_after_rollback | Farhan |
| AC-07 | test_version_table.cpp | rollback_creates_new_version, rollback_to_v0, later_versions_still_readable | Shivam |
| AC-08 | test_transactions.cpp | commit_makes_one_version, abort_leaves_everything, nested_begin_rejected, commit_without_begin | Farhan |
| AC-09/10 | test_history_blame.cpp | history_in_order, history_includes_delete_and_rollback, blame_last_change | Shivam |
| AC-11 | test_hash_table.cpp | hash_matches_tree_random_100k, collisions_still_correct, resize_keeps_all | Shivam |
| AC-12 | (leak tool) | see 06_Deployment.md §4 | All |
| AC-13 | test_cli.cpp | one test per PRD §14 row | Farhan |
| AC-14 | manual | timed demo rehearsal | All |

## 3. Edge-case checklist (from the mentor brief)
- [ ] Empty database (GET, RANGE, DIFF v0 v0, HISTORY, BLAME)
- [ ] One element (insert, delete, range)
- [ ] Duplicate keys (SET same key many times; same value twice)
- [ ] Delete then re-add
- [ ] Query a nonexistent version (negative, > head, malformed `@vx`)
- [ ] Rollback to v0
- [ ] DIFF of a version with itself
- [ ] Range with lo > hi
- [ ] Very long keys (10,000 chars)
- [ ] 100,000+ operations (random keys, fixed seed so failures repeat)
- [ ] Old versions unchanged after new updates (snapshot every version's contents, compare after)
- [ ] Sorted-order inserts (1, 2, 3, …) force every rotation type
- [ ] ABORT after SET and DEL of the same key
- [ ] Transaction containing SET a 1, SET a 2 → a = 2 after COMMIT (order matters)

## 4. How the persistence test should work (idea, not code)
Build versions with a fixed random seed. For a sample of versions, record the full in-order contents (via RANGE over all keys) into a plain array of strings. Continue applying 100,000 updates. Re-read each recorded version and compare entry by entry. Any difference means a shared node was mutated.

## 5. Before marking a task complete
- `ctest --output-on-failure` all green in Debug.
- Leak check on the test binary for memory-owning modules.
- Record in the PR: tests added, results, known limitations.

## 6. Test log (fill in)
| Date | Commit | ctest result | Leak check | Notes |
|---|---|---|---|---|
