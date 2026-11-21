# 05 — Testing Plan — ChronoDB (v2)

Tests use our own `tests/TestFramework.h` (TEST / CHECK / CHECK_EQ / SKIP) and run through CTest. Claude Code writes the framework and one example test per file; the module owner writes the rest and Claude Code reviews them.

## 1. Levels
- **Unit**: each structure alone.
- **Integration**: through the `ChronoDB` facade (hash = head, seals, transactions, undo/redo, rollback).
- **End-to-end / golden text**: through `CommandParser` with `std::istringstream`/`std::ostringstream`, **COLOR OFF and CLOCK fixed**, comparing the exact output with expected text stored in the test. Used for TREE, TRACE, DIFF, HISTORY, LOG, errors.
- **Performance**: `bench/benchmark.cpp` (Release build).
- **Memory**: leak checker on `chronodb_tests` and on `RUN demo/story.txt`.
- **Demo smoke test**: a test that runs `demo/story.txt` without pauses and checks it finishes without any `✖`/`ERR` except the expected ones (the TAMPER → VERIFY failure and the `HISTRY` typo).

## 2. Mapping to acceptance criteria
| AC | Test file | Suggested tests | Owner |
|---|---|---|---|
| AC-01, AC-04 | test_avl.cpp | set_get, update, all_four_rotations, delete_hides, delete_keeps_history, delete_then_readd | Hamza |
| AC-02, AC-03 | test_persistence.cpp | old_version_reads_old_value, v0_empty, **old_versions_unchanged_after_100k_updates (+ VERIFY ALL)** | Hamza |
| AC-05, AC-23 | test_range.cpp | range_sorted_inclusive, lo_gt_hi_empty, skips_tombstones, range_old_version, keys_prefix, keys_empty_prefix | Hamza |
| AC-06 | test_diff.cpp | same_version_empty, add_remove_change, different_shapes_after_rotations, after_rollback, stats_small_case | Farhan |
| AC-07 | test_version_table.cpp | rollback_new_version_zero_nodes, rollback_v0, later_versions_readable | Shivam |
| AC-08 | test_transactions.cpp | commit_one_version, abort_untouched, nested_rejected, commit_without_begin, order_set_a1_a2 | Farhan |
| AC-09, AC-10 | test_history_blame.cpp | history_order, includes_delete_rollback_undo, blame_last | Shivam |
| AC-11 | test_hash_table.cpp | random_100k_hash_equals_tree (incl. ROLLBACK/UNDO/REDO), forced_collisions, resize_keeps_all | Shivam |
| AC-13, AC-24 | test_cli.cpp | one test per PRD §14 row; did_you_mean_cases | Farhan |
| AC-15 | test_tree_printer.cpp | golden_7_keys, compare_counts_match_trace, empty_tree, cap_63 | Hamza |
| AC-16 | test_trace.cpp | rr_rotation_golden, lr_rotation_golden, node_count_same_trace_on_off | Hamza |
| AC-17 | test_export.cpp | dot_node_and_root_count, shared_nodes_once, html_written | Hamza |
| AC-18 | test_play.cpp | frame_count, database_unchanged (delay 0) | Hamza |
| AC-19 | test_hashviz.cpp | chain_sum_equals_size, longest_matches_stats | Shivam |
| AC-20 | test_time_query.cpp | before_v1_error, exact_match, between_versions, after_head, clock_backwards_rejected | Shivam |
| AC-21 | test_tags.cpp | resolve_everywhere, duplicate_rejected, force_moves | Shivam |
| AC-22 | test_undo_redo.cpp | undo_twice_redo_once, new_change_clears_redo, one_version_each, nothing_to_undo | Farhan |
| AC-25 | test_verify.cpp | clean_intact, tamper_detected_first_broken, earlier_seals_ok, merkle_changes_on_any_field | Shivam |
| AC-26 | test_stats.cpp | hand_computed_ratio | Farhan |
| — | test_dynamic_array.cpp, test_stack.cpp, test_pointer_set.cpp, test_merkle.cpp | basics, growth, deep copy, empty guards, FNV test vectors | owners |
| Console menu (CON-04) | test_console_app.cpp | startup, add mark (valid / invalid), change, delete confirm/cancel, search did-you-mean, time travel by version and clock, compare, history/blame, undo/redo/restore, group save/cancel, verify, tags, import, end of input, help | Shivam |
| AC-14 | test_demo.cpp | story_runs_without_unexpected_errors | Farhan |
| AC-12 | leak tool | see 06_Deployment.md §4 | All |

## 3. Edge-case checklist
- [ ] Empty database (GET, RANGE, KEYS, DIFF v0 v0, HISTORY, BLAME, TREE, STATS, HASHVIZ, VERIFY)
- [ ] One element (insert, delete, range, TREE)
- [ ] Duplicate keys; SET with the same value twice
- [ ] Delete then re-add
- [ ] Nonexistent version / tag / time; malformed `@vx`, `@"2026-13-40"`
- [ ] Rollback to v0; UNDO back to v0; REDO after a new change (must fail)
- [ ] DIFF of a version with itself; DIFF after a far rollback (stats show O(n))
- [ ] RANGE lo > hi; KEYS with a prefix that matches nothing
- [ ] Very long keys (10,000 chars), including in TREE (shortened) and EXPORT
- [ ] 100,000+ operations, fixed seed
- [ ] **Old versions unchanged after new updates** (+ VERIFY ALL)
- [ ] Sorted inserts 1..1000 (forces rotations; height ≤ 1.44·log₂(n+2))
- [ ] ABORT after SET and DEL of the same key; SET a 1, SET a 2 in one transaction → 2
- [ ] Commands that must be refused inside a transaction (ROLLBACK, UNDO, REDO, TAG)
- [ ] TRACE on/off gives identical trees and node counts
- [ ] COLOR OFF output has no escape characters (`\x1b`)

## 4. Persistence test idea (not code)
Fixed seed. While building versions, record a sample of versions' full contents (RANGE over everything) into plain arrays. Apply 100,000 more random SET/DEL/ROLLBACK/UNDO. Re-read each recorded version and compare entry by entry, then run VERIFY ALL. Any difference means a shared node was mutated.

## 5. Before marking a task complete
`ctest --output-on-failure` green (Debug) · leak check for memory-owning modules · PR lists the tests added, the results and any limitations.

## 6. Test log
| Date | Commit | ctest | Leak check | Notes |
|---|---|---|---|---|
| 2026-11-20 | M1–M6 on main | 179 passed, 0 failed, 1 skipped (stretch) | macOS leaks: 0 (tests + story); ASan/UBSan clean | report/leak_check.txt |

## 7. GUI manual test checklist (GUI-08)
Run `./build/chronodb_gui` from the project folder and tick each line.
| # | Check | Result |
|---|---|---|
| G-1 | Window opens at 1440×900, can be resized down to 1280×800; text never overlaps | Pass: 1440×900 opens, min size 1280×800 set; at 1100 px wide (screenshot option) nothing overlaps |
| G-2 | Top bar stays at the top while scrolling; nav buttons scroll smoothly to each section | Pass: bar stays on top in every scrolled screenshot; smooth nav scroll implemented (check by hand) |
| G-3 | Top-bar numbers match `STATS` in the console after the same commands, and count up when they change | Pass: after the story (with TAMPER) GUI and console STATS both show 15 versions, 9 keys, 49 nodes, 1.8× |
| G-4 | Search: a prefix lists matching keys; a typo offers "did you mean"; clicking selects the key | Implemented (keys + did-you-mean by edit distance); needs a click-through by a team member |
| G-5 | Undo / Redo work, look disabled when impossible, and are refused during a transaction | Implemented: disabled look from canUndo()/canRedo(); refused while Group changes is on; click-through needed |
| G-6 | Add key, Load sample class, Add 1,000 random, Edit, Group changes (Commit / Cancel) all change the database as in the console | Implemented (each calls set/del/begin/commit/abort and shows the Status as a toast); click-through needed |
| G-7 | Version scrubber and Restore change the selected version / head; the tree updates | Implemented; scrubber and Restore verified by code review; click-through needed |
| G-8 | Time Travel: viewing grid, jump to a time (steps shown), what changed, key timeline | Pass (screenshot 02): viewing grid, 18:00 → v10 in 4 steps, v8 → v14 diff, key timeline |
| G-9 | Under the Hood: tree new vs shared; Try an insert plays every step (prev/play/next, speed); Apply for real adds a version | Pass (screenshot 03): new vs shared, imbalance ring, RR rotation step on the sandbox; Apply for real needs a click |
| G-10 | Integrity: Verify scans the chain; Forge v3 (demo build) makes Verify stop at v3 | Pass (screenshot 04): Forge v3 then Verify stops at V3 (black block, “V3 WAS FORGED”) |
| G-11 | Guided Demo: all 8 scenes run, the story list jumps, Exit demo returns to the overview | Pass for scene 3 (screenshot 05) and the story parse (8 scenes, presenters); other scenes need a click-through |
| G-12 | Cards slide and fade in while scrolling; hover lifts buttons | Implemented (reveal 0.7 s ease-out, 0.08 s stagger; 2 px hover lift); screenshots use instant mode |
| G-13 | Keyboard: Cmd+Z, Cmd+Shift+Z, Cmd+F, keys 1–5 | Implemented (ignored while typing in a text field); needs a keyboard check by hand |
| G-15 | Watch the demo: the tour plays all 15 steps (about 49 s), spotlights each control, then the user's data, selection and window size come back | Pass: full real-time run traced (stops at 48.7 s), screenshots of steps 2, 5, 7, 9, 13 |
| G-14 | Below 1180 px wide the grids stack | Pass: at 1100 px the hero grid and section grids stack (normal min window is 1280, so only via --size) |

Run on 2026-11-21 (Apple M5, macOS) against branch `gui-build`. “Click-through needed” = the code path exists and was reviewed, but only a person clicking can tick it; please do that before the demo.
