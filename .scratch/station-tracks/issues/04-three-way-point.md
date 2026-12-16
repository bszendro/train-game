# 04: Three-way point 6157

**What to build:** the 6157 with three states and two drive boxes, one per side. Clicking a side's box selects that side, or goes back to straight if that side is already set. See [the spec](../spec.md#new-piece-types) and [drive boxes](../spec.md#drive-boxes).

**Blocked by:** 02

**Status:** resolved

- [x] Piece types can have several drive boxes, and each box defines what a click does to the state. Today's single box and its B↔C flip become the 2-state case; the existing curved-switch tests stay green
- [x] Catalog: 6157 (A→B line 200, A→C arc R647 18° left, A→D the same arc right; states 0 B, 1 C, 2 D). Test-first on joints and paths
- [x] Test-first: the two boxes' click rules (left box: 0→1, 1→0, 2→1; right box: 0→2, 2→0, 1→2), refused while a bogie is on the piece; each knob away from the track only when its side's state is set
- [x] `flipDriveBox` mirrors both boxes
- [x] Dump prints `B|C|D`
- [x] Headless check in `testing-log/` on a test GameMap: all three routes drawn, clicks cycle as specified, the locomotive takes each route

## Answer

A piece type now has a list `driveBoxes`; each `DriveBox` has `selects`, and a click throws to
that state, or back to 0 if it is already set. The knob is away from the track only while
`selects` is the state. `DriveBoxRef {piece, box}` names one box (`driveBoxAt` returns it). The
6157 has boxes at (60, +37) selecting C and (60, -37) selecting D. `flipDriveBox` reflects each box
about the track, so on the 6157 the two swap sides. Test GameMap:
`gamemaps/test/three-way-point.json`; checks: `testing-log/120` to `125`.
