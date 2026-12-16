# 05: Double slip 6164

**What to build:** the left double slip 6164: four joints, two crossing paths and two slip paths, two states (crossing / branch-off), one drive box at the middle. See [the spec](../spec.md#6164-double-slip).

**Blocked by:** 04

**Status:** ready-for-agent

- [ ] Catalog, test-first: joints A (0,0,180°), B (200,0,0°), C (0.139,−32.447,198°), D (199.861,32.447,18°); A→B line 200; C→D line 210 through (100,0); A→D arc then line, with R and L solved exactly (≈631, ≈5.2) so the path ends on D at 18°; C→B its point reflection about (100,0). Check tangent continuity at every segment boundary
- [ ] States: 0 crossing (A↔B, C↔D), 1 branch-off (A↔D, C↔B). Test-first: a bogie entering at each joint in each state takes the specified path and never throws anything
- [ ] Drive box at the middle on the D side, about 37 mm out; each click flips the state; refused while a bogie is on it
- [ ] Drawing: all four paths in full, overlapping at the centre
- [ ] Dump prints `crossing|branch`
- [ ] Headless check in `testing-log/` on a test GameMap: the locomotive runs through each of the four routes
