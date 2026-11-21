# Console UX summary (branch `console-ux`, 2026-11-21)

The console program `chronodb` now opens a **friendly numbered menu** for people who have never used a command-line database. The original command line is still there for experts (`--commands`). All five steps of `PROMPT_CONSOLE_UX_FOR_CLAUDE_CODE.md` were done in one go, with one commit per step. **Nothing is pushed.**

**Final checks:**
- Clean rebuild with **0 warnings**, with the GUI on and with `-DCHRONODB_GUI=OFF`.
- `ctest`: **200 passed**, 19 of them new.
- `leaks --atExit -- ./build/chronodb_tests`: **0 leaks**.
- A styled (non-plain) menu run: sample data → add a mark → time travel → undo → verify.
- The GUI still starts, and its Guided Demo still runs.

## What changed, per step
| Commit | Step |
|---|---|
| CON-01 (Farhan) | **`DEMO` removed from the console.** `Demo.h/.cpp` deleted (only CommandParser used them); `RUN` keeps working with its own small loop; the banner no longer mentions DEMO. `demo/story.txt` is kept, because the GUI and the tests need it. |
| CON-02 (Farhan) | **`ConsoleUI` toolkit:** monochrome styles with a plain mode, header and box, menu (number or first letters), ask, askNumber, askYesNo, pickFromList, paged table, ok / warn / err / tip. Every bad answer explains why and asks again; `?` opens help; end of input exits cleanly. |
| CON-03 (all) | **`ConsoleApp`, the menu app:** the startup screen, the 12 menu items plus Help, exactly as in the prompt, and the admin extras. `main.cpp`: the menu by default, `--plain`, `--commands`. |
| CON-04 (Shivam) | **`tests/test_console_app.cpp`:** 19 scripted tests covering every flow in the prompt. |
| CON-05 (Hamza) | **Docs:** README Console section and walkthrough, PRD §19, TRD §14, the new `docs/09_Code_Guide.md`, the Testing row and a report paragraph. |

## Files
- **New:**
  - `include/chronodb/ConsoleUI.h`, `src/ConsoleUI.cpp`
  - `include/chronodb/ConsoleApp.h`, `src/ConsoleApp.cpp`
  - `tests/test_console_app.cpp`
  - `docs/09_Code_Guide.md`
  - this file
- **Changed:**
  - `src/main.cpp`, `src/CommandParser.cpp` + `.h` (DEMO removed, RUN inlined)
  - `CMakeLists.txt` and the copy in `docs/06_Deployment.md`
  - README, CLAUDE.md, PRD, TRD, Testing, report
- **Removed:** `include/chronodb/Demo.h`, `src/Demo.cpp`.
- **Core data structures and the `ChronoDB` facade: unchanged.** The menu calls only the facade and the read-only helpers `TreePrinter`, `HashViz`, `Exporter`, `suggest::editDistance`. Lists use `DynamicArray`.

## How to use it
```
./build/chronodb             # the menu
./build/chronodb --plain     # the menu without colours or screen clearing
./build/chronodb --commands  # the original command line (HELP lists the commands; RUN demo/story.txt works)
```
At the start, answer **y** to load the sample class and press Enter to keep the name `clerk_ali`. Then type a menu number (or the first letters of an item), and **?** at any question for help. Results are one plain-English line plus a "tip" explaining the data structure, for example:
`Saved as v9. Only the path to this key was copied (4 nodes); everything else (5) is shared with v8.`

## Notes and anything left
- **Persistence:** ChronoDB keeps data in memory only (save-to-disk is out of scope), so the menu says so on exit.
- **Restore point:** "Undo would go back to …" shows the last version's author and message. The facade has no accessor for the exact undo target version, so the exact target is reported after the undo instead ("v10 created = state of v8").
- **Import and transactions:** if an imported file opens `BEGIN` without `COMMIT`, the transaction stays open in the engine. The menu's header only tracks groups opened from menu item 9.
- **Paths:** the HTML export writes to `exports/<name>.html` and import paths are relative to the folder ChronoDB was started from, so start it from the project folder.
- **Next steps:**
  - read and try the menu
  - `git push -u origin console-ux && gh pr create --fill`
  - the named driver of each step reviews their part for the viva
