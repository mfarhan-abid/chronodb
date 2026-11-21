# 06 — Deployment, Release & Submission — ChronoDB

For a course CLI project, "deployment" means: a clean build on every member's machine, a tagged release on GitHub, a leak-free test run, the demo, the report, and the viva.

## 1. Prepare for release
- [ ] All AC in PRD §15 pass (`ctest --output-on-failure`, Debug and Release).
- [ ] Zero compiler warnings.
- [ ] Leak check clean (§4) — save the output in `report/`.
- [ ] Benchmark run in **Release** build, numbers copied into the report.
- [ ] README has build steps and the member-to-module table.
- [ ] Every complexity claim in the report re-checked against the code (ask Claude Code to audit it).
- [ ] Story demo (`docs/08_Demo_Story.md`) rehearsed and timed (≤ 6 min); version numbers in `demo/story.txt` match a real run.
- [ ] `exports/sharing.html` screenshot and a TREE --compare screenshot are in the report.
- [ ] The release build uses `-DCHRONODB_DEMO_TOOLS=OFF` (no TAMPER backdoor).

## 2. Build system (reference `CMakeLists.txt`)
Tested with CMake + Ninja + g++ (works with spaces in the folder path). Claude Code should create this file during scaffolding.

```cmake
cmake_minimum_required(VERSION 3.16)
project(ChronoDB VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Windows + MinGW: link the C++ runtime statically so chronodb.exe runs outside the MSYS2 shell
if(MINGW)
  add_link_options(-static)
endif()

# Optional AddressSanitizer (macOS / Linux only):  cmake -B build-asan -DCHRONODB_ASAN=ON
option(CHRONODB_ASAN "Build with AddressSanitizer + UBSan" OFF)
if(CHRONODB_ASAN AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# TAMPER command (demo backdoor, see TRD D-17). Turn OFF for the release build:
#   cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF
option(CHRONODB_DEMO_TOOLS "Enable the TAMPER demo command" ON)

add_library(chronodb_core STATIC
  # core data structures
  src/Merkle.cpp
  src/NodePool.cpp
  src/PointerSet.cpp
  src/PersistentAVL.cpp
  src/Diff.cpp
  src/Clock.cpp
  src/VersionTable.cpp
  src/HashTable.cpp
  src/ChangeLog.cpp
  src/TransactionManager.cpp
  src/UndoRedo.cpp
  # insight layer
  src/TreePrinter.cpp
  src/Exporter.cpp
  src/HashViz.cpp
  # facade + interface layer
  src/ChronoDB.cpp
  src/Suggest.cpp
  src/CommandParser.cpp
  src/ConsoleUI.cpp
  src/ConsoleApp.cpp
)
target_include_directories(chronodb_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(CHRONODB_DEMO_TOOLS)
  target_compile_definitions(chronodb_core PUBLIC CHRONODB_DEMO_TOOLS)
endif()

add_executable(chronodb src/main.cpp)
target_link_libraries(chronodb PRIVATE chronodb_core)

file(GLOB CHRONODB_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
add_executable(chronodb_tests ${CHRONODB_TEST_SOURCES})
target_link_libraries(chronodb_tests PRIVATE chronodb_core)
target_include_directories(chronodb_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)

add_executable(chronodb_bench bench/benchmark.cpp)
target_link_libraries(chronodb_bench PRIVATE chronodb_core)

enable_testing()
add_test(NAME chronodb_tests COMMAND chronodb_tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
```

### Build and run commands
Windows (MSYS2 UCRT64 g++ + Ninja, in VS Code terminal or PowerShell, from the project folder):
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
.\build\chronodb.exe
```
macOS / Linux:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/chronodb
```
Release build for the benchmark:
```
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF
cmake --build build-release
./build-release/chronodb_bench
```
Desktop GUI (GUI-02..08): the same configure/build also builds `chronodb_gui` (Dear ImGui + GLFW are downloaded once by CMake FetchContent, so the first configure needs internet). Start it from the project folder: `./build/chronodb_gui`. To build without the GUI: `cmake -S . -B build-console -G Ninja -DCHRONODB_GUI=OFF`.

Run the story demo: start `chronodb` **from the project folder** (so `demo/` and `exports/` paths work), then type `DEMO` (with pauses) or `RUN demo/story.txt` (no pauses). Use the Debug build for the demo, because TAMPER is only compiled in when `CHRONODB_DEMO_TOOLS=ON`.

View exports:
- HTML: open `exports/sharing.html` in any browser (`open exports/sharing.html` on macOS).
- DOT (optional Graphviz, `brew install graphviz`): `dot -Tsvg exports/sharing.dot -o exports/sharing.svg && open exports/sharing.svg`.

In VS Code you can do all of this with the CMake Tools status bar: pick a kit (GCC/Clang/MSVC) → Build → Run CTest → Launch.

## 3. Release on GitHub
```
git checkout main && git pull
git tag -a v1.0 -m "ChronoDB v1.0 - final submission"
git push origin v1.0
gh release create v1.0 --title "ChronoDB v1.0" --notes "Final DSA project submission"
```
Keep the repo **private** until grading is finished; add the instructor as a collaborator if they ask for access.

## 4. Leak check (AC-12)
| OS | Tool | Command |
|---|---|---|
| Windows | Dr. Memory (drmemory.org) | `drmemory -- build\chronodb_tests.exe` → look for "0 leak(s)" in the summary |
| macOS | `leaks` (built in with Xcode tools) | `leaks --atExit -- ./build/chronodb_tests` → "0 leaks for 0 total leaked bytes" |
| Linux / WSL | Valgrind | `valgrind --leak-check=full ./build/chronodb_tests` → "definitely lost: 0 bytes" |
| Linux | AddressSanitizer | `cmake -S . -B build-asan -DCHRONODB_ASAN=ON && cmake --build build-asan && ./build-asan/chronodb_tests` |

Also add a debug counter: `NodePool::allocated()` should equal the number of nodes freed in its destructor (assert it in a test).
(uncertain) Dr. Memory support for the newest MinGW/MSVC versions changes between releases; if it fails, use WSL + Valgrind on Windows.

## 5. Rollback of a bad release
If something breaks after merging: `git revert <commit>` on `main` (never force-push), re-run tests, re-tag (`v1.0.1`).

## 6. Submission package
- GitHub repo link (or zip of the `v1.0` tag: `git archive --format=zip -o ChronoDB_v1.0.zip v1.0`)
- Report PDF (outline in `report/REPORT_OUTLINE.md`): problem, data-structure choices and why, complexities (honest DIFF worst case), memory decision, benchmark table/graph, member-to-module table, testing summary, limitations and improvements.
- Story demo script, exported HTML picture, and leak-check output.

## 7. After "deployment": viva readiness
- Each member explains their own modules AND one module they did not write.
- Run the Claude Code mock viva (CLAUDE.md §3, point 7) at least twice; use the questions in `docs/08_Demo_Story.md`.
