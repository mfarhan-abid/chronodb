# 08 — Demo Story: "Who changed the mark?"

A guided, about 6-minute presentation that shows every feature as part of one story. `DEMO` runs `demo/story.txt`: `#SCENE` prints a title, `#SAY` prints narration, `#PAUSE` waits for Enter, and every other line runs as a command and is echoed. Use `RUN demo/story.txt` (no pauses) as a smoke test.
All names and marks are **fictional**. Sample outputs below are illustrative, because the real numbers come from your code.

## Presenter roles
- **Narrator / driver** (types Enter): rotates per scene, so all three members speak.
- Scenes 1–2: Hamza (tree) · scenes 3–5: Shivam (versions, history) · scenes 6–8: Farhan (proof, numbers), then all for questions.

## demo/story.txt (give this to Claude Code to create as-is; edit freely)
```
#SCENE 1 · The class
#SAY ChronoDB never overwrites. Every change is a new version. Let's enter some marks.
CLOCK "2026-11-20 09:00"
COLOR ON
AUTHOR clerk_ali
SET 25k-0801:DS 78
SET 25k-0580:DS 91
SET 25k-0799:DS 66
SET 25k-0612:DS 84
SET 25k-0455:DS 59
SET 25k-0733:DS 72
SET 25k-0901:DS 88
SET 99k-0000:DS 50
TAG v8 marks-entered
TREE
#PAUSE
#SCENE 2 · Under the hood: path copying
#SAY Watch one update. Only the path from the root is copied; everything else is shared.
TRACE ON
SET 25k-0350:DS 61
TRACE OFF
TREE @v9 --compare v8
#SAY Green nodes are new in v9. Grey nodes are the same memory as v8.
#PAUSE
#SCENE 3 · A proper correction, as a transaction
AUTHOR prof_khan
BEGIN
SET 25k-0455:DS 64
SET 99k-0000:DS 0
COMMIT "Re-checked 25k-0455; zeroed test record"
BEGIN
SET 25k-0801:DS 100
ABORT
#SAY The aborted change left no trace: the head did not move.
LOG
#PAUSE
#SCENE 4 · The incident
CLOCK "2026-11-20 23:47"
AUTHOR night_user
BEGIN
SET 25k-0799:DS 96
COMMIT "fix typo"
#SAY Late at night, someone changed a mark from 66 to 96 with the message "fix typo"... or did they?
#PAUSE
#SCENE 5 · The investigation
DIFF @marks-entered @head
HISTORY 25k-0799:DS
BLAME 25k-0799:DS
GET 25k-0799:DS @"2026-11-20 18:00"
#SAY The time query used binary search over version timestamps.
KEYS 25k-07*
#PAUSE
#SCENE 6 · The proof: tamper-evident history
VERIFY ALL
TAMPER 25k-0580:DS 40 @v3
VERIFY ALL
#SAY Each version is sealed with a hash chain over Merkle tree hashes. A forged past cannot hide.
#PAUSE
#SCENE 7 · The fix
AUTHOR prof_khan
UNDO
GET 25k-0799:DS
REDO
UNDO
TREE @head --compare v10
#SAY Undo made zero new nodes: it is a pointer move, O(1).
#PAUSE
#SCENE 8 · The numbers
STATS
HASHVIZ
PLAY v1 v9 400
EXPORT v8 v9 exports/sharing.html
#SAY Open exports/sharing.html: two versions, one shared tree.
HISTRY 25k-0799:DS
#SAY ...and it even forgives typos. Thank you!
```
Note: TAMPER only works in a demo build (`CHRONODB_DEMO_TOOLS=ON`, the default for Debug). The version numbers in the script (v3, v8, v9, v10) must match your real run, so check them once with `LOG` and adjust.

## Illustrative screens
**TRACE (scene 2)**
```
→ compare 25k-0350 with 25k-0733 → go left        (copy #1)
→ compare 25k-0350 with 25k-0580 → go left        (copy #2)
→ compare 25k-0350 with 25k-0455 → go left        (copy #3)
→ create leaf 25k-0350                              (new #4)
→ balance factor at 25k-0580 = +2 → LL rotation    (2 new nodes)
✔ v9 created: 6 new nodes, 3 shared, height 4
(the exact keys, rotation and counts depend on your tree; this shows the format)
```
**DIFF (scene 5)**
```
~ 25k-0455:DS   59 → 64
~ 25k-0799:DS   66 → 96
+ 25k-0350:DS   61
~ 99k-0000:DS   50 → 0
stats: visited 14 of 11 + 9 nodes · skipped 2 shared subtrees
```
**STATS (scene 8)**
```
versions 13 · live keys 10
path copying      61 nodes
copy-everything  112 nodes   (1.8× more; at 100,000 ops the benchmark shows ~X×)
hash table 10 keys · 16 buckets · load 0.63 · longest chain 2
```
For a small demo the ratio is modest. Say so, then point to the benchmark slide where it is huge. That honesty earns marks.

## Likely instructor questions (prepare answers)
1. Why AVL and not a plain BST or a red-black tree? *(height guarantee; fewer copied nodes per update; rotation count)*
2. Why doesn't the rotation corrupt v8? *(new nodes; `const` fields; show the persistence test)*
3. Is DIFF always fast? *(No: O(n) worst case; show the stats line after a far rollback)*
4. Why is UNDO O(1)? *(a version is a root pointer)*
5. How does the hash table stay correct after UNDO? *(D-05)*
6. Could someone forge history without VERIFY noticing? *(the seal chain; FNV is not cryptographic, honest limitation)*
7. Two collision strategies, why? *(chaining in HashTable vs open addressing in PointerSet: trade-offs)*
8. Where do the nodes get freed? *(arena, D-03; show the leak report)*
