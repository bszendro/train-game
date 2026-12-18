# 05: Loading exact-system GameMaps

**What to build:** the GameMap loader reads maps in the exact system. A map says which track system it uses. An exact-system map places one anchor piece absolutely and every other piece by attaching one of its joints to a placed joint. Any further connection is declared, and every connection is checked by exact equality: a mismatch is a load error. Fleischmann maps load as today. See [the spec](../spec.md#decisions), decisions 1, 2, 6 and 10, and the ADR from 01.

**Blocked by:** 01, 04

**Status:** ready-for-agent

- [ ] A map-level field names the track system; a missing field means Fleischmann, so every existing map loads unchanged
- [ ] Exact maps: the anchor piece has `"anchor": {"at": [[a, b, c, d], [a, b, c, d]], "heading": k}`, its x and y as integer coefficients of 1, √2, √3 and √6 in eighths of a millimetre, and k an index from 0 to 23 (steps of 15°). Other pieces use the existing `attach` syntax. No piece but the anchor may have an absolute pose, and `at` with floats is a load error in an exact map
- [ ] Test-first, on a small exact test catalogue or the real one: a loop that closes loads; a declared connection that misses by any amount, a heading that is off by 15°, a second anchor, and a piece type from the other system are each a load error naming the pieces and joints
- [ ] Mixing piece types from both systems in one map is a load error
- [ ] The track system is chosen in one place, from the map's field: it picks the catalogue and the placement mode, and nothing else in the loader, `Layout`, movement or drawing asks which system a map uses (see [Keeping the systems apart](../spec.md#keeping-the-systems-apart))
- [ ] Exact placement and checks are a step before `Layout`: they compute the exact poses, check every connection, then place the pieces in `Layout` with their `double` poses. `Layout` and ADR-0002's check-free mode are unchanged
- [ ] `game/src/main.cpp` stops hardcoding `fleischmannCatalog()`: the loader takes the catalogue from the chosen system
- [ ] Placed pieces get their `double` poses from the exact ones, so rendering and movement work as for Fleischmann maps
- [ ] A test GameMap in `gamemaps/test/` with an exact loop (for example R1-30 × 12) and a `testing-log/` record of it loading and the locomotive running round
