# 06: The locomotive runs laps

**What to build:** after Start, a locomotive drawn as a box on two bogies runs laps around the layout at the GameMap's speed. Esc and Start again restart it from its start position. As settled in [Train movement model](../../train-game-mvp/issues/06-train-movement-model.md) (including its 2026-12-15 amendment) and [Track and locomotive rendering](../../train-game-mvp/issues/09-track-rendering.md).

**Blocked by:** 04 (A GameMap's track drawn on the game screen)

**Status:** resolved

- [x] Core, test-first: the bogie position (placed piece, entry, exit, s); the pose at s (point, and heading in the locomotive's facing direction) on lines and arcs, from either entry (item 5 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md))
- [x] Core, test-first: signed walk over any number of pieces, forward and backward, with the state read only when a bogie enters a piece; off the track = leaving through an unconnected joint or entering through a `null` route (items 3 and 4)
- [x] Core, test-first: the rear bogie is the front bogie walked back by the bogie spacing (a parameter in tests, the constant 100 mm in the game); body pose = midpoint of the two bogie points, direction rear → front; if either bogie is off the track after a move, the front bogie reverts and the speed becomes 0 (items 4 and 6)
- [x] Core, test-first: time step: each frame moves `speed × dt` with dt clamped to 0.1 s; negative speed backs up (item 7); all core numbers are `double`
- [x] Loader, test-first: `train.start` `{piece, entry, distance}` and the temporary signed `train.speed` (mm/s); errors for an unknown piece or entry, a `null` route at `entry`, `distance` outside [0, path length], and the rear bogie off the track
- [x] The example GameMaps use speed 300 mm/s
- [x] Locomotive drawn last: a 190×36 mm body (150,30,30) with a 1 mm outline (20,20,20), and a 40×30 mm cab (200,70,60) centred 70 mm ahead of the body centre; no bogie dots
- [x] `--fixed-dt <seconds>`, on automatically with `--script` (default 1/60); normal play uses the measured, clamped dt
- [x] Dump adds the front bogie's piece / entry / exit / s / x / y / heading, the speed, and the rear bogie's x / y
- [x] `testing-log/` records: dumps at two frame counts show the expected distance travelled; a run over one lap's worth of frames shows the locomotive back near its start; screenshots on a straight and on a curve show the body sitting on the track; Esc + Start puts the locomotive back at its start

## Answer

Resolved. Core: `core/include/train/locomotive.hpp` / `core/src/locomotive.cpp` (BogiePos, enterAt, poseAt, signed walk, rearBogie, bodyPose, step; kBogieSpacing 100, kMaxDt 0.1), tests in `core/tests/locomotive_tests.cpp` and `loader_tests.cpp`. The loader reads `train.start` / `train.speed` into `GameMap::train` (optional: a map without `train` still loads, no locomotive); `loadGameMap` takes the bogie spacing as a third parameter (default `kBogieSpacing`). Game: locomotive drawn last in `track_draw.cpp`, `--fixed-dt`, dump fields `loco_*`/`rear_*` (game screen only; heading in degrees as `loco_heading_deg`). Example GameMaps use 300 mm/s. Manual checks: `testing-log/013`-`017` (distance, lap, screenshots, Esc+Start, fixed-dt clamp).
