# 00 — Overview: ChronoDB through the AI-DLC

This repository follows the AI Engineering Handbook lifecycle (The Study Room, "AI-DLC"): an idea becomes a PRD, the PRD becomes a TRD, the TRD becomes an implementation plan, and the plan becomes tested, released work. Each stage has its own document so that AI-assisted coding is driven by agreed requirements, not by an incomplete prompt.

```
01 Product idea        -> docs/PROPOSAL.md            (done: approved proposal)
02 PRD                 -> docs/01_PRD.md              WHAT + WHY + acceptance criteria
03 TRD                 -> docs/02_TRD.md              HOW: structures, interfaces, decisions
04 Implementation plan -> docs/03_Implementation_Plan.md   tasks, owners, milestones
05 Development & validation
     Implementation    -> docs/04_Implementation.md   coding rules
     Testing           -> docs/05_Testing.md          test plan, AC mapping
     Release readiness -> docs/06_Deployment.md       build, release tag, submission, viva
   Glossary            -> docs/07_Glossary.md
```

## Document status
| Doc | Status | Owner of edits |
|---|---|---|
| PROPOSAL | Approved by course | Team |
| 01_PRD | Draft v1 — team review needed | Team (all three) |
| 02_TRD | Draft v1 — open decisions marked **OPEN** | Team, one decision owner each |
| 03_Implementation_Plan | Draft v1 — owners are a proposal | Team |
| 04–07 | Ready to use | Team |

"Approved" here means the three members agreed in a meeting and wrote the date in the doc's review history. No document is approved just because it exists.

## Where AI fits (and where it does not)
- Claude Code acts as a **mentor** (see `CLAUDE.md`): it explains, reviews, quizzes and scaffolds.
- The team writes every core data structure. This is a graded Data Structures project and each member must be able to defend their own module in the viva.
- The AI never edits the PRD or TRD silently. Changes go through a decision record (TRD §11).

## Lifecycle gates we use
1. **PRD gate** — every FR has an acceptance criterion; scope and exclusions are agreed.
2. **TRD gate** — interface contract (TRD §5) agreed and signatures frozen; memory-ownership decision made.
3. **Milestone gates** — each milestone in the plan ends with `ctest` passing on `main`.
4. **Release gate** — all AC in the PRD verified, leak check clean, benchmark numbers in the report, tag `v1.0`.
