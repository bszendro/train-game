Label: wayfinder:map

# Model train game: MVP

## Destination

A handoff-ready spec for the MVP slice: a native cross-platform (Windows/Linux/macOS) game with a Start/Quit menu, a scrollable top-down GameMap showing a hand-edited layout of straight and curved pieces, and a train (for the MVP a single locomotive, drawn as a box on two bogies) running laps on it; Esc returns to the menu. Every decision needed to build it is locked: tech stack, piece catalog geometry, layout representation and file format, train movement model.

## Notes

- Planning only: tickets produce decisions, not code. Building starts after the map is done.
- Every session consults `GLOSSARY.md` (GameMap, Layout, Piece type, Placed piece, Train, Locomotive, Wagon) and uses `docs/adr/` for hard-to-reverse decisions. HITL sessions call the "grilling" and "domain-modeling" skills.
- Standing preferences (settled while charting, 2026-12-08):
  - No web tech (no JS/TS). Stack decided: see [ADR 0001](../../docs/adr/0001-cpp20-sdl3-imgui-no-engine.md).
  - User's host is macOS; the agent works in a Linux Docker container and must be able to run the app and check screenshots itself.
  - Piece types use real Fleischmann Profi H0 geometry; world units are **millimetres**.
  - The layout representation must be **switch-ready** (pieces with 3+ endpoints) even though the MVP only implements straight and curve.
  - MVP test layouts: (a) a minimal R1 oval, (b) the outer loop of `Gleisplan.jpg` without switches (all-R2). Geometry closure is unit-tested with test pieces, not with these files (2026-12-15, see [Core library unit tests](issues/10-core-unit-tests.md)).
  - Procedural rendering (rails as lines, sleepers as ticks, the locomotive as a box), no sprites.
  - Train starts automatically at a fixed speed; player can only scroll. No zoom in the first version (withdrawn 2026-12-14).
  - On Start, one fixed layout file is loaded. Invalid file → ImGui modal error popup the player can only close, back to the menu.
  - The MVP draws only the locomotive, on **two bogies** 100 mm apart (restored 2026-12-15 after the one-bogie box overhung curves; see [Train movement model](issues/06-train-movement-model.md)); the model allows 1–2 bogies per vehicle.

## Decisions so far

<!-- one line per closed ticket: [title](issues/NN-slug.md): gist -->

- [Tech stack options for a small native 2D game](issues/01-tech-stack-options.md): front-runner C++ + raylib 6.2 (+ rlImGui/raygui); close second C++ + SDL3 + Dear ImGui (ImDrawList world rendering, smoother AA); Godot 4.7 if an engine is acceptable. Open point: is raylib's MSAA-only AA good enough for thin sleepers when zoomed out.
- [Fleischmann Profi H0 track geometry](issues/03-profi-track-geometry.md): gauge 16.5 mm, track spacing 63.5 mm; curves R1 356.5 / R2 420 mm in 36°/18° pieces; 6101 = 200 mm; switches 18° branch R 647 mm. The plan's outer loop as drawn is ~13 mm short of closing (rail-joint play absorbs it); an all-R2 variant closes exactly. Default stock: locomotive 190 mm / bogie points 100 mm, wagon 105 / 46 mm.
- [Choose the tech stack](issues/02-choose-tech-stack.md): C++20, CMake + FetchContent, SDL3 + Dear ImGui (`SDL_Renderer` backend, world drawn via `ImDrawList`), no engine; core library separate from the game executable. Host macOS, agent in Linux Docker.
- [Layout representation model](issues/04-layout-representation.md): hybrid — placed pieces store absolute pose **and** joint connections; no gap checks (bogies jump); arcs as centre/radius/start/sweep; y-up mm, radians CCW; GameMap size bounds the camera only. MVP scope cut to the locomotive alone (two bogies since 2026-12-15). ADR 0002.
- [Layout file format](issues/05-layout-file-format.md): JSON with comments, mm + degrees; pieces placed by `at` or `attach` (defaults: my joint A → previous piece's first free joint), optional ids, structured `{piece, joint}` refs, `connections` to close loops, temporary `train.speed`; catalog built into code, curved pieces turn left A→B.
- [Train movement model](issues/06-train-movement-model.md): piece type = joints + `paths` keyed (entry, exit) + per-state `route: entry → exit | null` (null = can't enter); bogie position (piece, entry, exit, s), state read only on entering; signed walk over any number of pieces, backwards direct; off track = unconnected joint or null route → revert + stop; signed speed (300 mm/s in examples); variable dt clamped 0.1 s; `double` throughout. Amended 2026-12-15: MVP locomotive on two bogies 100 mm apart, box centred between them.
- [Agent verification environment](issues/07-agent-verification-environment.md): SDL `offscreen` driver + software renderer, no X; CMake 4.5.1 / Ninja 1.13.2 in the image, SDL 3.4.22 / ImGui 1.93.1 via FetchContent; `headless` preset (`SDL_UNIX_CONSOLE_BUILD=ON`); flags `--gamemap`, `--window`, `--fixed-dt`, `--script` (wait / key / shot+dump / dump, exit 2 on bad script); append-only `testing-log/` records. Rules in `docs/agents/manual-testing.md`. No zoom in v1.
- [Camera controls](issues/08-camera-controls.md): 1 mm = 1 pt, high pixel density on; arrow keys/WASD at 1000 pt/s (diagonal normalised) + wheel/trackpad at 40 pt/unit (Shift = horizontal); view starts centred on the locomotive, clamped to the GameMap (centred on axes smaller than the window); resizable window keeps its centre; script gains `keydown`/`keyup`/`scroll`.
- [Track and locomotive rendering](issues/09-track-rendering.md): style A "Model" from the prototype, as is: felt-green background, 40 mm ballast, 30×3 mm sleepers at ~7.5 mm evenly spaced per piece, 1 mm rails at ±8.25 mm, rail joiners at joints, arcs tessellated by ImGui max error 0.3 px; locomotive 190×36 mm dark red box with a lighter cab, centred between its two bogies. No debug overlay.
- [Core library unit tests](issues/10-core-unit-tests.md): Catch2 v3 via FetchContent, `core_tests` run by `ctest --preset headless`; test-first with the `tdd` skill (rules in `docs/agents/unit-testing.md`); tests use a test catalog passed in (`S100`, `C90`, fake `SW`), never Fleischmann values; joints stored, not derived; tolerance 1e-6 mm/rad; camera maths (pan speeds in one tweakable settings struct) and script parser move into core.
- [Screen flow](issues/11-screen-flow.md): two screens (menu, game) plus a load-error modal over the menu; centred ImGui menu "Model Train" with Start/Quit, keyboard nav, Start focused; Esc in game discards state (Start reloads the file), Esc on menu does nothing; window close quits at once; no on-screen text in game; dump `screen=menu|game|error` (+ `error=`).
- [Project skeleton](issues/12-project-skeleton.md): `core/` (`train_core`, `core_tests`), `game/` (`model_train`), `gamemaps/` (+ `test/`), FetchContent pins in `cmake/Dependencies.cmake`; window "Model Train" 1280×800 pt resizable; plain executable everywhere, `gamemaps/` copied beside it post-build (no `.app`); `default` preset Ninja/Debug/host compiler, CMake ≥ 3.28; warnings as errors on our targets in `headless` only; user checks macOS via `docs/host-build.md` smoke checklist at milestones.

## Not yet specified

_Nothing: every ticket is resolved and the way to the destination is clear. Building can start._

## Out of scope

- Switch behaviour (routing, toggling), buffer stops, sidings: format is switch-ready, behaviour is a later effort.
- Wagons in the MVP (the model allows them; not drawn or simulated yet), gap checks/gap-filling pieces.
- A layout editor, layout picker, multiple trains, throttle/reversing, scenery beyond track, sprite art.
- Graphics refinement (probably vector images replacing procedural drawing): a later effort; the MVP keeps the procedural style from [Track and locomotive rendering](issues/09-track-rendering.md).
- A web/JS prototype.
