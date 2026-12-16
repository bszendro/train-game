# 02: Standard points 6170/6171, curve 6138, straight 6114

**What to build:** the plain pieces 6138 and 6114 and the standard points 6170/6171, with one drive box each on the side away from the branch. Plus the optional `"flipDriveBox": true` on a placed piece. See [the spec](../spec.md#new-piece-types) and [drive boxes](../spec.md#drive-boxes).

**Blocked by:** 01

**Status:** resolved

- [x] Catalog: 6138 (R647, 18°), 6114 (straight 100), 6170 (A→B line 200, A→C arc R647 18°, states B/C) and 6171 (mirror). Test-first on joint poses and path lengths, using the tolerance helpers
- [x] Drive box of 6170/6171: beside the root half, away from the branch, clear of both routes' ballast; knob toward the track in B, away in C
- [x] Loader: optional `"flipDriveBox"` boolean mirrors the piece's drive box(es) across the track; a non-boolean value is a load error shown in the popup. Test-first on the loaded box pose
- [x] Dump prints 6170/6171 as `B|C`
- [x] A small test GameMap with a 6170 and a 6171 (one flipped), checked headless with a screenshot and dump in `testing-log/`: both routes drawn, a click throws, the locomotive follows the state

## Answer

6114, 6138, 6170 and 6171 are in the catalog; the two points use the existing single drive box
(centre 60 mm along from A, 37 mm from the straight, away from the branch) and the dump prints `B|C`
with no change. `"flipDriveBox": true` on a placed piece mirrors its box across the track:
`DriveBox` now carries `trackDistance`, so `driveBoxPose` reflects the box about the track, on a
curved switch too. Catalog geometry is tested in `core/tests/catalog_tests.cpp`. Test GameMap:
`gamemaps/test/standard-points.json`; checks: `testing-log/100` to `104`.
