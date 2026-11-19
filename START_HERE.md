# START HERE — ChronoDB v2 AI-DLC Pack

**ChronoDB v2: a time-travel key-value store that shows its own data structures.**
It draws its persistent AVL tree (new vs shared nodes), traces every rotation, exports a picture of versions sharing memory, plays history as a time-lapse, supports time queries, tags and undo/redo, catches forged history with Merkle seals, and tells it all as the story "Who changed the mark?".

Structure follows the AI Engineering Handbook (The Study Room, AI-DLC): Overview → PRD → TRD → Implementation Plan → Implementation → Testing → Deployment → Glossary, plus the demo story.

| File | What it is | Who reads it |
|---|---|---|
| `VS_CODE_SETUP_AND_ROADMAP.md` | MacBook setup (Windows too), install commands, 8-week roadmap | You (first) |
| `PROMPT_FOR_CLAUDE_CODE.md` | Prompt to paste into Claude Code (fresh start, or upgrade from v1) | You → Claude Code |
| `CLAUDE.md` | Mentor rules; Claude Code loads it automatically | Claude Code |
| `docs/00_Overview.md` | Lifecycle map, what v2 is, gates | Everyone |
| `docs/PROPOSAL.md` | Original proposal text | Everyone |
| `docs/MENTOR_BRIEF.md` | Your mentor brief + v2 teaching addendum (3.13–3.21) | Claude Code |
| `docs/01_PRD.md` | FR-01..29, NFRs, edge cases, AC-01..27 | Everyone |
| `docs/02_TRD.md` | 3-layer architecture, interfaces, complexity table, decisions D-01..D-18 | Everyone |
| `docs/03_Implementation_Plan.md` | Tasks T-00..T-32, owners, 8 milestones | Everyone |
| `docs/04_Implementation.md` | Coding rules, branch/PR workflow | Everyone |
| `docs/05_Testing.md` | Test plan, golden tests, AC mapping | Everyone |
| `docs/06_Deployment.md` | Tested CMakeLists.txt, build/demo/release/leak check | Everyone |
| `docs/07_Glossary.md` | Terms | Everyone |
| `docs/08_Demo_Story.md` | The story demo script + viva questions | Everyone |
| `report/REPORT_OUTLINE.md` | Final report skeleton | Everyone |

### What changed from v1
- **Added:** TREE (with --compare), TRACE, EXPORT (.dot/.html), PLAY, HASHVIZ, STATS memory meter, coloured DIFF with stats, LOG --graph, time queries + CLOCK, tags, UNDO/REDO, KEYS prefix search, did-you-mean, VERIFY + TAMPER (Merkle seals), smart prompt and banner, guided DEMO story, branches (stretch).
- **Removed:** real persistent delete (Plan B), now a "future improvement" in the report; save-to-disk.
- **Plan:** 8 weeks, 33 tasks, with a "core complete" gate in week 4 before any visual work.

Before coding, the team should agree on: PRD §7 and §14, TRD §5 signatures, decisions marked OPEN in TRD §11, and the owners in plan §2.
