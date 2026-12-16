# 02: Curved switch piece types on the track

**What to build:** 6174 and 6175 join the built-in catalog with their joints, paths and two states. A GameMap can place them and set their initial state, a bad state is a load error, and they are drawn with both routes. See [the spec](../spec.md#piece-types-6174-and-6175).

**Blocked by:** 01 (Paths as segment sequences)

**Status:** resolved

- [x] Catalog: 6174 (turns left) and 6175 (mirror image, turns right), with joints A root, B inner branch (exactly a 6120), C outer branch (63.5 mm line then R1 36°), with the paths and states from the spec's tables (0 = B, 1 = C; B and C always route to A)
- [x] Loader, test-first: a `"state"` outside the piece type's states is a load error naming the piece (test catalog: `SW` with a too-high state, a plain piece with state 1, a negative state)
- [x] Movement, test-first (test catalog): a facing entry follows the current state into B or into C; an entry from B or C leads to A in either state
- [x] Both routes drawn in full in the "Model" style; the overlap at the root looks like one track
- [x] Dump: one `switch_<id>=B|C` line per switch (piece id, or index when there is none)
- [x] A test GameMap in `gamemaps/test/` with a 6174 and a 6175 on a small loop; a `testing-log/` record with screenshots of both switches in each state (set in the file) and the dump lines, and the locomotive running through a facing switch on each route

## Answer

Resolved in dc77520. 6174/6175 in the catalog, `gamemaps/test/curved-switches.json`, switch dump lines. Checks: `testing-log/040`-`043`. Code review fixes: 41f658d.
