# 01: The rear bogie keeps the route it travelled

**Status:** resolved

**Bug:** after a trailing entry into a switch through the branch it is *not* set to, the locomotive's rear bogie jumps to the other branch as soon as the front bogie leaves the switch through A.

**Cause:** the rear bogie is not stored: every frame it is the front bogie walked back by the bogie spacing (`rearBogie`). Walking backward across a switch's root A asks the switch's *state* which path to take, not the branch the train actually came through.

**Decisions** (grilled 2026-12-20):

- `Locomotive{front, rear, speed}`: two named bogies, and `step` walks both by the same signed distance. If either would be off the track, neither moves and the speed becomes 0.
- No runtime spacing check or correction. The invariant is the drive-box rule: no throw while either bogie is on the switch, and the shortest switch path (~224 mm) is longer than the bogie spacing (100 mm). Wagons will need this revisited.
- `placeLocomotive(layout, front, speed, spacing)` is the only way to create a locomotive: it places the rear once by walking back from the front (by the switch states at that moment), nullopt if the rear would be off the track. The loader's start check and the reset in `main.cpp` use it. The GameMap format is unchanged.
- `spacing` leaves `step`, `describe`, `requestThrow` and `drawLocomotive`; they read `loco.rear`. Dump keys are unchanged; `rear_x`/`rear_y` are always printed.

## Tasks

- [x] Core, test-first (test catalog): trailing entry through B into a switch set to C, stepped until the front has left through A: the rear stays on the B path and never moves further between frames than the distance stepped
- [x] Core: `Locomotive` stores its rear bogie, `placeLocomotive`, `spacing` removed from `step`, `describe`, `requestThrow`; callers updated
- [x] `testing-log/` record: on a GameMap with a trailing entry from the unset branch, the `rear_x`/`rear_y` dump lines stay on the travelled branch after the front bogie leaves the switch

## Answer

Fixed: `Locomotive` stores `rear`; `placeLocomotive` places it from the front once; `step` walks both (`core/src/locomotive.cpp`). Regression test "after a trailing entry from the unset branch the rear bogie stays on its branch" in `core/tests/locomotive_tests.cpp`. Check: `testing-log/158`.
