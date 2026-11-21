# ChronoDB GUI — Final Design Spec (Dear ImGui)

**The source of truth, in this order:**
1. `gui/design/prototype/index.html`: open it in a browser. It is the working, animated design; scroll it and click it.
2. `gui/design/screens/*.png`: high-resolution captures of every section.
3. This file: exact values and behaviour, and what every control calls in `ChronoDB`.

---

## 1. The idea in one paragraph
One **single scrolling page**. **No sidebar.**
- A floating glass **top bar** holds the brand, round navigation buttons, live stats, search, undo/redo and the author avatar.
- The first screen is a **bento dashboard**:
  - the big **CHRONODB** wordmark and a floating 3-D-looking tree in the centre,
  - a dark "selected key" card on the left,
  - a dark "version list" on the right,
  - four small feature cards along the bottom.
- Scrolling down reveals four more sections: **Time Travel**, **Under the Hood**, **Integrity** and **Guided Demo**. Cards **slide and fade in** as they enter the view.
- The look is **frosted glass in black, white and grey only**: no colour accents, no neon.

## 2. Colour tokens
| Token | Value | Used for |
|---|---|---|
| `bgTop` / `bgBottom` | `#D6D6D9` → `#C4C4C8` | page gradient (vertical) |
| `blobLight` | `#FFFFFF` at 60–80% | soft blurred light spots behind the glass |
| `blobDark` | `#9A9AA1` at 35% | one soft darker spot |
| `glass` | `#FFFFFF` at **46%** | light glass cards |
| `glassStrong` | `#FFFFFF` at 66–90% | insets, rows, version cards, tiles |
| `glassEdge` | `#FFFFFF` at 70% | 1 px border of light glass |
| `dark` | `#141417` at **84%** | dark glass cards |
| `darkEdge` | `#FFFFFF` at 10% | 1 px border of dark glass |
| `darkInset` | `#FFFFFF` at 8% | insets on dark cards |
| `ink` | `#0F0F11` | text, black buttons |
| `text` / `muted` / `faint` | `#121214` / `#5F5F66` / `#9A9AA1` | text on light |
| `onDark` / `onDarkMuted` | `#F2F2F3` / `#A2A2A9` | text on dark |
| bar and progress gradient | `#FFFFFF` → `#A1A1AA` (on dark); `#111113` → `#6B6B73` (on light) | progress tracks, bars, tiles |

**Status without colour:**
- added = solid white tag
- changed = grey outlined tag
- removed = dashed outline
- forged = solid black block
- new tree node = filled white (on dark) or filled black (on light)
- shared node = outlined

## 3. Type
| Style | Font (bundled in `gui/assets/fonts/`) | Size |
|---|---|---|
| Hero wordmark "CHRONODB" | Oswald Bold, uppercase, vertical gradient `#121214` → `#8D8D95` | 118 |
| Section titles ("EVERY VERSION, ANY TIME") | Oswald Bold uppercase | 54 |
| Card titles ("VERSION LIST", "JUMP TO A TIME") | Oswald SemiBold uppercase | 22–30 |
| Big numbers (15, 1.8×, v10, 2,280×) | Inter Medium, tight letter spacing | 30–64 |
| Body, buttons | Inter Medium | 13–15 |
| Labels | Inter Medium, `muted` | 12 |
| Icons | `lucide.ttf` merged into the Inter fonts (range U+E000–U+E4FF) | 15–20 |

Lucide codepoints: database E0B1 · clock E08B · network E129 · shield-check E1FF · play E140 · pause E132 · skip-back E163 · skip-forward E164 · undo-2 E2A1 · redo-2 E2A0 · search E155 · plus E141 · minus E120 · pencil E1F9 · history E1F5 · trash-2 E18E · arrow-left-right E24A · layers E104 · dices E2C5 · x E1B2 · check E070 · hash E0F2 · sliders-horizontal E29A · layout-grid E105 · arrow-right E04D · link E108 · zap E1B4 · tag E183 · chevron-right E073 · calendar E067 · user E19F · expand E21A · maximize E116.

## 4. Shapes and spacing
| Item | Value |
|---|---|
| Page content width | max 1440, side padding 28, centred |
| Card radius | 30 (version cards 24, insets 20, tiles 22) |
| Gaps | 16 between cards · 70 between sections |
| Top bar | height ~68, radius 34, floats 12 px from the top and stays there while scrolling |
| Buttons | pill 44 high (radius 22) · small pill 34 · round buttons 46 (small 34, hero play 56–72) |
| Hero grid | columns 300 / flexible / 312 · hero row 520 high (plus the toolbar row above it) · bottom row 250 |
| Window | designed at 1440 × 900; minimum 1280 × 800 |

## 5. Frosted glass in ImGui (no real blur)
ImGui cannot blur what is behind a window, so the glass is faked. On this soft background it reads as frosted glass, as the prototype shows.
1. **Background:** draw the vertical gradient with `AddRectFilledMultiColor`. Then draw 4 "blobs", each as about 24 concentric filled circles with very low alpha (2–4%) and growing radius. That gives a blurred spot.
2. **Shadow:** behind each card, 6 expanding rounded rectangles with alpha 1.5% each, offset 8 px down.
3. **Body:** `AddRectFilled` with rounding, using `glass` (46% white) or `dark` (84% near-black).
4. **Edge:** `AddRect` 1 px with `glassEdge` / `darkEdge`.
5. **Highlight:** a 1 px line, 80% white, along the top inside edge (light cards only).

Keep these steps in one helper: `GlassPanel(rect, Style::Light|Dark)`.

## 6. Motion
| Effect | Rule |
|---|---|
| Scroll reveal | Each card remembers the first frame its rectangle is inside the visible area. From then on, over 0.7 s with ease-out (cubic): alpha 0 → 1, offset 28 px → 0, scale 0.985 → 1. Neighbouring cards are delayed by 0.08 s each. |
| Count-up | Top-bar numbers count from 0 to their value over 1.1 s on start and whenever they change. |
| Hero tree | Floats up and down 8 px on a 6 s sine. |
| Hover | Buttons and cards lift 2 px. Version cards slide 4 px left. |
| Nav buttons | Smooth-scroll to the section: lerp ScrollY toward the target, 12% of the distance per frame. |
| Tree step player | Nodes move to their new positions with ease-out over 0.55 s, keyed by node key (so a rotation visibly moves nodes). The current node gets a white ring; an imbalanced node gets a thick white ring with a dark halo. Default 1.1 s per step; speed 0.5× / 1× / 2×. |
| Verify scan | One block every 0.17 s; a checked block turns solid white; a forged block turns solid black and the scan stops there. |
| Progress bars | Width animates over 1 s when the value changes. |

---

## 7. Layout and behaviour of every part
All database work goes through the `ChronoDB` facade (`include/chronodb/ChronoDB.h`). GUI lists use the project's own `DynamicArray` / `Stack`; the GUI never keeps its own copy of the database.

### 7.1 Top bar (sticky)
| Element | Behaviour | Calls |
|---|---|---|
| "CHRONODB." | Brand; click = scroll to top | — |
| Round nav buttons: grid · "Time-travel store" pill · clock · tree · shield · play | Scroll to Overview / Overview / Time Travel / Under the Hood / Integrity / Guided Demo | — |
| Stats: Versions saved · Live keys · Tree nodes · Memory saved | Live numbers with count-up | `versions().head()+1`, `stats().liveKeys`, `stats().nodesAllocated`, copyEverything ÷ nodesAllocated |
| Search (round) | Opens a glass popover: type a prefix to see matching keys; if nothing matches, "did you mean …" using `suggest::editDistance` against existing keys; click a result to select that key everywhere | `db.keys(prefix, out)` |
| Undo / Redo | Disabled look when not possible; refused during a transaction | `db.undo()`, `db.redo()` |
| Author avatar | Popover: clerk_ali, prof_khan, night_user, + custom name | `db.setAuthor()` |

### 7.2 Overview (first screen)
| Element | Behaviour | Calls |
|---|---|---|
| **Left dark card: selected key** | Segments (Key / Selected / version); key name in Oswald; value old → new; "changed in" versions; tree depth bar; last-changed-by avatar + time; two tiles (hash bucket, number of versions) with a grey gradient fill; History and Blame buttons | `db.history`, `db.blame`, `table()` bucket of the key |
| **Toolbar above the hero** | + Add key (popover: roll-number field + subject chips + value stepper) · Load sample class · Add 1,000 random · Edit selected · Group changes (transaction toggle; while on, a small staged counter and Commit/Cancel appear) · Full-screen | `set`, `del`, `begin`, `commit`, `abort` |
| **Hero glass stage** | Tagline, "CHRONODB" wordmark, the floating head tree (nodes new in the last version = black, others outlined) and a version scrubber (drag = select a version for the whole page; ticks; "head" label) | `versions().rootOf(v)`, `PointerSet` |
| **Right dark card: version list** | Latest 4 versions as light cards: "v11 · NIGHT_USER", change tag, message + time, new-nodes bar, **Restore**; filter button (all / by author / tagged); "All N versions" opens a full list popover | `versions().info(v)`, `db.rollback("vN")` |
| **Bottom row** | Dark "Tree view" mini card (→ Under the Hood) · Memory saved (ratio + bar) · Undo card (O(1), 0 nodes, undo/redo) · Hash table bars (one bar per bucket, height = chain length) · Dark "Integrity" card (→ Integrity) | `stats()`, `table()` |

### 7.3 Section 02: Time Travel ("EVERY VERSION, ANY TIME")
| Card | Behaviour | Calls |
|---|---|---|
| Viewing vN (light, wide) | Grid of key/value tiles for the selected version (selected key = dark tile); tag chip | `db.range("", "\x7f", "@vN", out)` |
| Jump to a time (dark) | Time chips + custom picker; strip of 11 dots showing the binary-search steps (mid points lit); big result "v10"; "found in N steps" | `@"YYYY-MM-DD HH:MM"` through `getAt` / `resolve` |
| What changed (light) | Two version chips (from → to); rows with added / changed / removed tags | `db.diff(a, b, out, stats)` |
| Key timeline (light) | Dots for each change with value and version · author; Full history, Blame, Restore | `db.history`, `db.blame`, `db.rollback` |

### 7.4 Section 03: Under the Hood ("SEE THE DATA STRUCTURES")
| Card | Behaviour | Calls |
|---|---|---|
| Persistent AVL tree (dark, wide) | Nodes as 58 px circles, x = in-order index, y = depth; new = white, shared = outlined; step bar with caption, progress, prev / play / next | `rootOf(v)`, `PointerSet` |
| Try an insert (light) | Preset keys (LL / LR / no rotation) + Random key. Runs on a **sandbox**: `pavl::insert(sandboxPool, headRoot, key, val, head+1, &recorder)` with a GUI `TraceSink` that records events, so the database is not changed. An "Apply for real" pill then calls `db.set`. | `pavl::insert`, `TraceSink` |
| Memory (light) | Segments live / 1k / 10k / 100k. Live = current DB; the others are the measured `chronodb_bench` numbers: 1k = 9,389 vs 362,581 (38×) · 10k = 127,472 vs 36,590,647 (287×) · 100k = 1,611,417 vs 3,675,399,517 (2,280×) | `stats()` |

### 7.5 Section 04: Integrity ("HISTORY YOU CAN TRUST")
| Card | Behaviour | Calls |
|---|---|---|
| Seal chain (light, wide) | Block per version (v, author, short seal); animated scan; three formula insets (node hash, version seal, checked once) | `db.verify("vN", first)`, `versions().info(v).seal` |
| Verify (dark) | Shield, status title, **Verify whole history** (white pill); **Forge v3 · demo only** only in builds with `CHRONODB_DEMO_TOOLS` | `db.verify("all", first)`, `db.tamper(...)` |

### 7.6 Section 05: Guided Demo ("WHO CHANGED THE MARK?")
| Card | Behaviour |
|---|---|
| Stage (dark, wide) | "scene 03 / 08", presenter chip, big Oswald title, one-sentence narration, a 3-card "before → what happens → result" strip, player (prev / play / next + progress) |
| Story (light) | 8 scenes (done = black number, current = black pill, future = faint); click to jump |

Each scene **actually runs** its commands from `demo/story.txt` on a separate demo `ChronoDB`. "Exit demo" returns to the overview with the demo database kept. Presenters: Hamza scenes 1–2, Shivam 3–5, Farhan 6–8.

### 7.7 Footer
Team chips and course name.

## 8. Responsiveness
- Below a 1180 px window width, the hero grid stacks: left card, then the hero, then the version list, then the bottom row.
- The sections' two-column grids also stack.
- Text never overlaps, and long keys are shortened with "…".
