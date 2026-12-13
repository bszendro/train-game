Label: wayfinder:map

# Model train game: MVP

## Destination

A handoff-ready spec for the MVP slice: a native cross-platform (Windows/Linux/macOS) game with a Start/Quit menu, a scrollable top-down GameMap showing a hand-edited layout of straight and curved pieces, and a train (for the MVP a single locomotive, drawn as a box on one bogie) running laps on it; Esc returns to the menu. Every decision needed to build it is locked: tech stack, piece catalog geometry, layout representation and file format, train movement model.

## Notes

- Planning only: tickets produce decisions, not code. Building starts after the map is done.
- Every session consults `GLOSSARY.md` (GameMap, Layout, Piece type, Placed piece, Train, Locomotive, Wagon) and uses `docs/adr/` for hard-to-reverse decisions. HITL sessions call the "grilling" and "domain-modeling" skills.
- Standing preferences (settled while charting, 2026-12-08):
  - No web tech (no JS/TS). Stack decided: see [ADR 0001](../../docs/adr/0001-cpp20-sdl3-imgui-no-engine.md).
  - User's host is macOS; the agent works in a Linux Docker container and must be able to run the app and check screenshots itself.
  - Piece types use real Fleischmann Profi H0 geometry; world units are **millimetres**.
  - The layout representation must be **switch-ready** (pieces with 3+ endpoints) even though the MVP only implements straight and curve.
  - MVP test layouts: (a) a minimal R1 oval, (b) the outer loop of `Gleisplan.jpg` without switches, as the acceptance test that the geometry closes.
  - Procedural rendering (rails as lines, sleepers as ticks, the locomotive as a box), no sprites.
  - Train starts automatically at a fixed speed; player can only scroll (and zoom if cheap).
  - On Start, one fixed layout file is loaded. Invalid file → ImGui modal error popup the player can only close, back to the menu.
  - ~~Each vehicle is placed by two bogies~~ superseded by [Layout representation model](issues/04-layout-representation.md): MVP draws only the locomotive on one bogie; the model allows 1–2 bogies per vehicle.

## Decisions so far

<!-- one line per closed ticket: [title](issues/NN-slug.md): gist -->

- [Tech stack options for a small native 2D game](issues/01-tech-stack-options.md): front-runner C++ + raylib 6.2 (+ rlImGui/raygui); close second C++ + SDL3 + Dear ImGui (ImDrawList world rendering, smoother AA); Godot 4.7 if an engine is acceptable. Open point: is raylib's MSAA-only AA good enough for thin sleepers when zoomed out.
- [Fleischmann Profi H0 track geometry](issues/03-profi-track-geometry.md): gauge 16.5 mm, track spacing 63.5 mm; curves R1 356.5 / R2 420 mm in 36°/18° pieces; 6101 = 200 mm; switches 18° branch R 647 mm. The plan's outer loop as drawn is ~13 mm short of closing (rail-joint play absorbs it); an all-R2 variant closes exactly. Default stock: locomotive 190 mm / bogie points 100 mm, wagon 105 / 46 mm.
- [Choose the tech stack](issues/02-choose-tech-stack.md): C++20, CMake + FetchContent, SDL3 + Dear ImGui (`SDL_Renderer` backend, world drawn via `ImDrawList`), no engine; core library separate from the game executable. Host macOS, agent in Linux Docker.
- [Layout representation model](issues/04-layout-representation.md): hybrid — placed pieces store absolute pose **and** joint connections; no gap checks (bogies jump); arcs as centre/radius/start/sweep; y-up mm, radians CCW; GameMap size bounds the camera only. MVP scope cut to the locomotive alone on one bogie. ADR 0002.
- [Layout file format](issues/05-layout-file-format.md): JSON with comments, mm + degrees; pieces placed by `at` or `attach` (defaults: my joint A → previous piece's first free joint), optional ids, structured `{piece, joint}` refs, `connections` to close loops, temporary `train.speed`; catalog built into code, curved pieces turn left A→B.
- [Train movement model](issues/06-train-movement-model.md): piece type = joints + `paths` keyed (entry, exit) + per-state `route: entry → exit | null` (null = can't enter); bogie position (piece, entry, exit, s), state read only on entering; signed walk over any number of pieces, backwards direct; off track = unconnected joint or null route → revert + stop; signed speed (300 mm/s in examples); variable dt clamped 0.1 s; `double` throughout.

## Not yet specified

- **Camera controls**: edge-pan vs. arrow keys/WASD vs. trackpad/mouse drag (host is macOS), zoom range, clamping to GameMap bounds. The camera is our own world→screen transform.
- **Track rendering detail**: line widths, sleeper spacing, how arcs are tessellated in `ImDrawList`, what is drawn at piece joints, colours, the locomotive box's size and colour (centred on its bogie, rotated to the facing heading). Hangs on the catalog geometry and the layout representation.
- **Screen / state flow**: menu → game → (error modal) → menu, Esc handling, Quit. Probably small; may stay an implementation detail.
- **Project skeleton**: repo layout, exact pinned versions, how macOS/Windows builds are checked by hand. Mostly settled by the stack decision; the remainder may fold into the agent verification environment.
- **Testing strategy**: test framework for the core library; what is unit-tested (geometry chaining, closure check, arc-length positioning) vs. checked by screenshot.

## Out of scope

- Switch behaviour (routing, toggling), buffer stops, sidings: format is switch-ready, behaviour is a later effort.
- Wagons in the MVP (the model allows them; not drawn or simulated yet), gap checks/gap-filling pieces.
- A layout editor, layout picker, multiple trains, throttle/reversing, scenery beyond track, sprite art.
- A web/JS prototype.
