# ChronoDB — Final Report Outline (v2)

1. **Title page** — university, course, section, members with roll numbers.
2. **Introduction & problem** — from PROPOSAL.md, plus the v2 idea: a store that shows its own data structures.
3. **Requirements summary** — FR/NFR tables from docs/01_PRD.md; what was removed and why (Plan B delete, save-to-disk).
4. **Architecture** — the three-layer diagram from docs/02_TRD.md §2.
5. **Data structure choices and why** — persistent AVL (vs plain BST, red-black, copy-everything) · HashTable with chaining vs PointerSet with open addressing · version table (dynamic array + binary search by time) · stacks (transactions, diff walk, undo/redo) · change log · Merkle hashes + seal chain · edit-distance DP. For each: what a different choice would cost.
6. **Memory ownership** — D-03, the options considered, leak-check evidence.
7. **Complexity table** — every operation, each row re-checked against the code; DIFF's O(n) worst case and FNV's "tamper-evident, not secure" stated honestly.
8. **Seeing it work** — screenshots: TREE --compare (new vs shared nodes), a TRACE of an LR rotation, the exported HTML of two versions sharing nodes, HASHVIZ, STATS.
9. **Benchmark** — method, machine, Release build; table + bar chart of nodes/time for path copying vs copy-everything at 1k / 10k / 100k operations.
10. **Testing** — levels, AC coverage table, golden tests, persistence + VERIFY test, leak report.
11. **Demo** — the "Who changed the mark?" story, scene by scene.
12. **Member-to-module table** — who wrote what (matches the git history).
13. **Limitations and improvements** — real persistent delete, saving to disk, reclaiming garbage nodes, a cryptographic hash (SHA-256) for real security, a GUI.
14. **References** — Driscoll, Sarnak, Sleator & Tarjan (1989) "Making Data Structures Persistent"; Merkle (1987) on hash trees; course textbook; AI Engineering Handbook (The Study Room); note on how Claude Code was used (mentor/reviewer, not author).
