# 03: Buffer stop 6116

**What to build:** a one-joint piece with no path, drawn as 50 mm of track and a ~6 mm bumper beam. A locomotive reaching it stops. See [the spec](../spec.md#6116-buffer-stop).

**Blocked by:** none

**Status:** resolved

- [x] Core, test-first: a piece type with one joint and no paths loads, connects, and can't be entered: a locomotive running onto it stops (speed 0) with its front bogie no further than the joint
- [x] Track drawing handles a piece with no path: the 6116 is drawn as a 50 mm stub (ballast, sleepers, rails) with the bumper beam at its far end
- [x] Headless check in `testing-log/`: a test GameMap with a straight run into a 6116; a screenshot after the locomotive has stopped shows the body clear of the beam

## Answer

`6116` is in the catalog: one joint, no path, one state routing A to `kDeadEnd`. The core already
stopped a locomotive at such a piece, so the new core tests (test-catalog piece `BS`) passed without
a logic change. `PieceType::stubLength` (50 for the 6116) gives the look: the drawing runs track from
joint A into the piece and puts a 6 mm bumper beam just beyond it (50..56 mm). Test GameMap:
`gamemaps/test/buffer-stop.json`; check: `testing-log/110-buffer-stop.md`.
