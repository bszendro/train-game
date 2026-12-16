# 06: The whole of Gleisplan.jpg as the default GameMap

**What to build:** rows a–e added to the default GameMap, with the outer-loop gap split into two 6.553 mm gaps on row d and the known jumps recorded. See [the spec](../spec.md#default-gamemap).

**Blocked by:** 01, 02, 03, 04, 05

**Status:** resolved

- [x] Row d placed with its own `"at"` (x = 475.000 in today's frame) and built as 6171, 6114, 6 × 6101, 6114, 6164, 6101; row c built as 6170, 6114, 7 × 6101, 6114, 6157; rows a, b, e as in the spec's table, with both 6116s
- [x] Connections for the two 6.553 mm gaps, 6157 C ↔ 6164 D, row e 6170 C ↔ 6164 C, and row b 6138 ↔ 6157 D
- [x] Row c's 6170 uses `"flipDriveBox": true`; no drive box overlaps another box or any track's ballast
- [x] Layout moved up and `size` recomputed with an equal margin on all sides
- [x] Switch ids and starting states as in the spec; `sw-left-outer` at C
- [x] The closure checker (successor of `testing-log/070-default-two-loops-map-check.cpp`) reports exactly the spec's jump list, and every other connection within 1e-6 mm; result recorded in `testing-log/`
- [x] Headless check in `testing-log/`: screenshot of the whole map, a full lap of the outer loop with unchanged switch states, and one run per siding (throw, drive in, stop at the buffer stop for rows a and e; through the 6157 for row b)
- [x] The smoke checklist in `docs/host-build.md` updated for the new switches

## Answer

`gamemaps/default.json` has the whole of `Gleisplan.jpg` (95 pieces, 2950 x 1046.352, 35 mm margin).
No core change. Row d and the right end's first 6125 each have their own `"at"`, so the loop's gap
splits into two 6.553 mm ones. The checker reports five jumps: those two, 8.409 mm (6157 C - 6164 D),
0.850 mm (row e's 6170 C - 6164 C; the spec said about 1.0, as (0.61, 0.78)) and 0.264 mm (row b -
6157 D; the spec said about 0.4). Everything else closes within 1e-6 mm. The default locomotive runs
west along the bottom and there is no reverse, so it can't reach the buffer stops of rows a and e;
those two runs used copies of the map with only the train start changed. Checks:
`testing-log/140` to `145`.
