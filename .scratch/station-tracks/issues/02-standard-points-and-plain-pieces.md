# 02: Standard points 6170/6171, curve 6138, straight 6114

**What to build:** the plain pieces 6138 and 6114 and the standard points 6170/6171, with one drive box each on the side away from the branch. Plus the optional `"flipDriveBox": true` on a placed piece. See [the spec](../spec.md#new-piece-types) and [drive boxes](../spec.md#drive-boxes).

**Blocked by:** 01

**Status:** ready-for-agent

- [ ] Catalog: 6138 (R647, 18°), 6114 (straight 100), 6170 (A→B line 200, A→C arc R647 18°, states B/C) and 6171 (mirror). Test-first on joint poses and path lengths, using the tolerance helpers
- [ ] Drive box of 6170/6171: beside the root half, away from the branch, clear of both routes' ballast; knob toward the track in B, away in C
- [ ] Loader: optional `"flipDriveBox"` boolean mirrors the piece's drive box(es) across the track; a non-boolean value is a load error shown in the popup. Test-first on the loaded box pose
- [ ] Dump prints 6170/6171 as `B|C`
- [ ] A small test GameMap with a 6170 and a 6171 (one flipped), checked headless with a screenshot and dump in `testing-log/`: both routes drawn, a click throws, the locomotive follows the state
