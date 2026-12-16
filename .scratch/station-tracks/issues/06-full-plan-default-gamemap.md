# 06: The whole of Gleisplan.jpg as the default GameMap

**What to build:** rows a–e added to the default GameMap, with the outer-loop gap split into two 6.553 mm gaps on row d and the known jumps recorded. See [the spec](../spec.md#default-gamemap).

**Blocked by:** 01, 02, 03, 04, 05

**Status:** ready-for-agent

- [ ] Row d placed with its own `"at"` (x = 475.000 in today's frame) and built as 6171, 6114, 6 × 6101, 6114, 6164, 6101; row c built as 6170, 6114, 7 × 6101, 6114, 6157; rows a, b, e as in the spec's table, with both 6116s
- [ ] Connections for the two 6.553 mm gaps, 6157 C ↔ 6164 D, row e 6170 C ↔ 6164 C, and row b 6138 ↔ 6157 D
- [ ] Row c's 6170 uses `"flipDriveBox": true`; no drive box overlaps another box or any track's ballast
- [ ] Layout moved up and `size` recomputed with an equal margin on all sides
- [ ] Switch ids and starting states as in the spec; `sw-left-outer` at C
- [ ] The closure checker (successor of `testing-log/070-default-two-loops-map-check.cpp`) reports exactly the spec's jump list, and every other connection within 1e-6 mm; result recorded in `testing-log/`
- [ ] Headless check in `testing-log/`: screenshot of the whole map, a full lap of the outer loop with unchanged switch states, and one run per siding (throw, drive in, stop at the buffer stop for rows a and e; through the 6157 for row b)
- [ ] The smoke checklist in `docs/host-build.md` updated for the new switches
