# START HERE — ChronoDB AI-DLC Pack

This pack follows the AI Engineering Handbook (The Study Room, AI-DLC) structure:
Overview → PRD → TRD → Implementation Plan → Implementation → Testing → Deployment → Glossary.

| File | What it is | Who reads it |
|---|---|---|
| `VS_CODE_SETUP_AND_ROADMAP.md` | Tools to install, exact setup steps, week-by-week roadmap | You (first) |
| `PROMPT_FOR_CLAUDE_CODE.md` | The prompt to paste into Claude Code in VS Code | You → Claude Code |
| `CLAUDE.md` | Mentor rules; Claude Code loads it automatically every session | Claude Code |
| `docs/00_Overview.md` | Lifecycle map and document status | Everyone |
| `docs/PROPOSAL.md` | Your proposal text (from the .pages file) | Everyone |
| `docs/MENTOR_BRIEF.md` | Your full mentor brief (teaching order 3.1–3.12) | Claude Code |
| `docs/01_PRD.md` | What & why: FR/NFR, edge cases, acceptance criteria AC-01..14 | Everyone |
| `docs/02_TRD.md` | How: architecture, interfaces, complexity table, decisions D-01..D-11 | Everyone |
| `docs/03_Implementation_Plan.md` | Tasks T-00..T-17, owners, milestones | Everyone |
| `docs/04_Implementation.md` | Coding rules and branch/PR workflow | Everyone |
| `docs/05_Testing.md` | Test plan mapped to AC | Everyone |
| `docs/06_Deployment.md` | Tested CMakeLists.txt, build/release/leak-check/submission | Everyone |
| `docs/07_Glossary.md` | Terms | Everyone |
| `report/REPORT_OUTLINE.md` | Final report skeleton | Everyone |

Steps: install tools (roadmap Part A) → create `dsa/final dsa project` and copy this pack in (Part B) → open that folder in VS Code → paste the prompt into Claude Code.

Before coding, the team should review and agree: PRD §7 and §14, TRD §5 signatures, and decisions marked OPEN in TRD §11. Module owners in the plan are a proposal — change them if you want.
