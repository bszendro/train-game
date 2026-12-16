# 05: Double slip 6164

**What to build:** the left double slip 6164: four joints, two crossing paths and two slip paths, two states (crossing / branch-off), one drive box at the middle. See [the spec](../spec.md#6164-double-slip).

**Blocked by:** 04

**Status:** resolved

- [x] Catalog, test-first: joints A (0,0,180°), B (200,0,0°), C (0.139,−32.447,198°), D (199.861,32.447,18°); A→B line 200; C→D line 210 through (100,0); A→D arc then line, with R and L solved exactly (≈631, ≈5.2) so the path ends on D at 18°; C→B its point reflection about (100,0). Check tangent continuity at every segment boundary
- [x] States: 0 crossing (A↔B, C↔D), 1 branch-off (A↔D, C↔B). Test-first: a bogie entering at each joint in each state takes the specified path and never throws anything
- [x] Drive box at the middle on the D side, about 37 mm out; each click flips the state; refused while a bogie is on it
- [x] Drawing: all four paths in full, overlapping at the centre
- [x] Dump prints `crossing|branch`
- [x] Headless check in `testing-log/` on a test GameMap: the locomotive runs through each of the four routes

## Answer

`doubleSlip` in `core/src/catalog.cpp`. Solving the A -> D arc and straight exactly gives
R = 100 / tan 9 = 631.375 and a straight of exactly 5 mm (the spec said about 5.2). The drive box is
at (100, 40), not 37: at 37 its corner touched the A -> D route's ballast. `PieceType::stateNames`
names states in the dump (`crossing`, `branch`), for a switch with no root; `branchOf` is not
meaningful for the 6164. Test GameMaps: `gamemaps/test/double-slip.json` and
`double-slip-diagonal.json`; checks: `testing-log/130` to `134`.
