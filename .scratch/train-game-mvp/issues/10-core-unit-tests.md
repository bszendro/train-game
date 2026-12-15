Type: grilling
Status: resolved
Label: wayfinder:grilling

# Core library unit tests

## Question

Which test framework does the core library use (e.g. Catch2, doctest, GoogleTest, fetched via FetchContent), how are tests run (`ctest` through the CMake presets), and which behaviours are covered by unit tests rather than checks in the running app: piece geometry and joint chaining from `attach`, the layout file loader and its errors, closure of the R1 oval and the Gleisplan outer loop, the signed walk across pieces, off-track detection, and arc-length positioning? What numeric tolerance do the tests use?

Checks in the running app are already settled in [Agent verification environment](07-agent-verification-environment.md).

## Answer

Resolved 2026-12-15 (grilling). Working rules for build sessions are in [`docs/agents/unit-testing.md`](../../../docs/agents/unit-testing.md), pointed to from `CLAUDE.md`. No ADR: every choice here is cheap to reverse.

**Guiding rule:** tests check the code that works with piece types, never the catalog's values. Fleischmann is only a reference, and piece types will later come from external files. Tests use their own piece types with round numbers.

**Framework:** Catch2 v3 via FetchContent, pinned to a release tag (the build session picks the current v3 tag and records it, like SDL and ImGui).

**Running:** a `core_tests` executable linked only against the core library (no SDL, no ImGui), cases registered with CTest via `catch_discover_tests`. `CMakePresets.json` gets test presets `headless` and `default` matching the build presets; `BUILD_TESTING` on by default. In the container: `cmake --build --preset headless && ctest --preset headless`. Unit tests pass before any check in the app.

**Test-first:** build sessions write the core library test-first with the `tdd` skill. A skill only loads when a session judges it relevant, so the rule is written down in `docs/agents/unit-testing.md`.

**Piece types store joints and paths separately.** Nothing derives joint B from a curve's radius and sweep, so there is no calculation to test. Matching path ends to joints is done by hand, once, when a piece type is added.

**Catalog passed in:** the loader and the Layout take the catalog (piece types by name) as a parameter; the game passes the built-in Fleischmann table. One shared test catalog in one test helper file, joints and paths written by hand:
- `S100`: straight, 100 mm.
- `C90`: curve, r = 100, 90°, turning left A → B (four make a circle).
- `SW`: a fake piece with three joints and two states, one state with a "can't enter" route at a joint. Not a real switch; switch behaviour stays out of scope.

**Tolerance:** one shared constant, absolute **1e-6**, for mm (positions, lengths, s) and radians. Angle differences are wrapped into (−π, π] before comparison. Helpers `requireNear(point, point)` and `requireSameAngle(a, b)` wrap Catch2's `WithinAbs`.

**Covered by unit tests** (layouts built in code from the test catalog unless stated):

1. **Placing pieces:** `at` puts joint A at the pose; `attach` puts my joint on the target with opposite heading: A on B continues straight, a curve attached by B turns right, an explicit `to` to an earlier piece, the default `to` = previous piece's first free joint in letter order, evaluated before `connections`; every connection is mutual. Joint positions and directions checked, angles modulo 2π.
2. **Closure:** four `C90` close a circle; two `S100` + four `C90` close an oval. The last piece's B coincides with the first piece's A in position and direction. The shipped all-R2 Gleisplan outer loop is **not** unit-tested; this closure test replaces the map's earlier "acceptance test that the geometry closes". The outer loop stays as a test GameMap for the app.
3. **Signed walk:** forward inside a piece; forward across one joint (enter by J, leave by `route[J]`); forward across several pieces in one step (250 mm over 100 mm pieces); entering by B runs the B→A path (s from the entry joint, world point backwards along the geometry); backward across a joint lands at (X, J, length(X→J) − remainder); landing exactly on s = length or 0 stays on the piece and on the track; forward d then backward d returns to the same position, across joints too; a full lap of a closed loop returns to the start.
4. **Off the track:** forward through an unconnected joint (lone `S100`); backward through the entry joint; entering through a "can't enter" route (`SW`); at train level, either bogie off the track reverts the front bogie and sets speed 0, including the rear bogie alone going off when backing toward a free end.
5. **Pose at s:** point and direction on a line; on an arc (r = 100, 90°) at the midpoint (100·sin 45°, 100·(1 − cos 45°)) from either entry; heading follows the locomotive's facing direction, not flipped when backing, correct after entering by B.
6. **Two bogies and body pose:** rear bogie 100 mm along the track behind the front, on one piece, across a joint, and on an arc (chord < 100). The spacing is passed in as a parameter, not hard-coded in tests. Body pose = midpoint of the bogie points, direction rear → front: a small core function, one test on a straight and one on an arc.
7. **Time step:** dt = 0.5 s moves exactly as far as 0.1 s (clamp); N steps of dt equal one step of N·dt (N·dt ≤ 0.1), across joints too; negative speed backs up, speed 0 doesn't move.
8. **Loader** (inline JSON strings using the test catalog; each failure checks that loading fails and the message names the problem):
   - syntax and top level: bad JSON, unknown `format`, `size` missing or malformed;
   - pieces: unknown piece type, first piece without `at`, both `at` and `attach`, duplicate id, unknown id or joint in a reference, unresolvable default `to` (no previous piece, or no free joint), a joint connected twice (by `attach` or `connections`);
   - train start: unknown piece or entry, "can't enter" route at `entry`, `distance` outside [0, path length], rear bogie off the track (e.g. distance 50 on a lone `S100`);
   - success: one valid file yields the described poses, connections and start position, defaults (`state` 0, `attach` {}) included.
   Shipped `gamemaps/*.json` files (broken ones included) are not loaded by unit tests; the app checks cover them.
9. **Camera maths** (moved into core): clamping to the GameMap, centring on an axis smaller than the window, keeping the centre on resize, key panning with diagonal normalisation, wheel panning. Pan speeds (1000 pt/s, 40 pt per wheel unit) live together in one named settings struct, easy to tweak; camera functions take them as parameters and tests pass their own values.
10. **Script parser** (moved into core): `--script` string → list of commands, key names kept as strings; unknown command, wrong argument count or bad number returns an error (the app turns it into exit code 2). Key-name → SDL mapping and running the commands stay in the game.

**Not unit-tested** (checked in the running app per [Agent verification environment](07-agent-verification-environment.md)): drawing (sleeper spacing, ballast, colours, arc tessellation), screens and their flow, the error popup, real key and wheel input, the shipped GameMap files.
