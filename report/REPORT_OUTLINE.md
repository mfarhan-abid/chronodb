# ChronoDB — Final Report Outline

1. **Title page** — university, course, section, members with roll numbers.
2. **Introduction & problem** — from PROPOSAL.md (shortened).
3. **Requirements summary** — FR/NFR table from docs/01_PRD.md.
4. **Architecture** — diagram from docs/02_TRD.md §2.
5. **Data structure choices and why** — for each: persistent AVL (vs plain BST, vs red-black, vs copy-everything), hash table (chaining vs open addressing, FNV-1a), version table (dynamic array), stack (transactions, diff traversal), change log (HISTORY/BLAME). For each: what a different choice would cost.
6. **Memory ownership** — decision D-03, options considered, leak-check evidence.
7. **Complexity table** — every operation; each row re-checked against the code. DIFF: state the O(n) worst case honestly.
8. **Benchmark** — method, machine, Release build, table + graph: nodes allocated and time for path copying vs copy-everything over 100,000 operations.
9. **Testing** — test levels, AC coverage table, edge cases, persistence test result, leak-check output.
10. **Demo** — student-marks scenario and sample output.
11. **Member-to-module table** — who wrote what (matches git history).
12. **Limitations and improvements** — e.g. real persistent delete, persistence to disk, reclaiming aborted-transaction nodes, branching versions.
13. **References** — Driscoll et al. 1989 "Making Data Structures Persistent"; course textbook; AI Engineering Handbook (The Study Room); note on how Claude Code was used (mentor/reviewer, not author).
