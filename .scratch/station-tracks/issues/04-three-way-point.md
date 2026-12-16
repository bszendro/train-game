# 04: Three-way point 6157

**What to build:** the 6157 with three states and two drive boxes, one per side. Clicking a side's box selects that side, or goes back to straight if that side is already set. See [the spec](../spec.md#new-piece-types) and [drive boxes](../spec.md#drive-boxes).

**Blocked by:** 02

**Status:** ready-for-agent

- [ ] Piece types can have several drive boxes, and each box defines what a click does to the state. Today's single box and its B↔C flip become the 2-state case; the existing curved-switch tests stay green
- [ ] Catalog: 6157 (A→B line 200, A→C arc R647 18° left, A→D the same arc right; states 0 B, 1 C, 2 D). Test-first on joints and paths
- [ ] Test-first: the two boxes' click rules (left box: 0→1, 1→0, 2→1; right box: 0→2, 2→0, 1→2), refused while a bogie is on the piece; each knob away from the track only when its side's state is set
- [ ] `flipDriveBox` mirrors both boxes
- [ ] Dump prints `B|C|D`
- [ ] Headless check in `testing-log/` on a test GameMap: all three routes drawn, clicks cycle as specified, the locomotive takes each route
