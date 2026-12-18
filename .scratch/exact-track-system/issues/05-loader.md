# 05: Loading exact-system GameMaps

**What to build:** the GameMap loader reads maps in the exact system. A map says which track system it uses. An exact-system map places one anchor piece absolutely and every other piece by attaching one of its joints to a placed joint. Any further connection is declared, and every connection is checked by exact equality: a mismatch is a load error. Fleischmann maps load as today. See [the spec](../spec.md#decisions), decisions 1, 2, 6 and 10, and the ADR from 01.

**Blocked by:** 01, 04

**Status:** resolved

- [x] A map-level field names the track system; a missing field means Fleischmann, so every existing map loads unchanged
- [x] Exact maps: the anchor piece has `"anchor": {"at": [[a, b, c, d], [a, b, c, d]], "heading": k}`, its x and y as integer coefficients of 1, √2, √3 and √6 in eighths of a millimetre, and k an index from 0 to 23 (steps of 15°). Other pieces use the existing `attach` syntax. No piece but the anchor may have an absolute pose, and `at` with floats is a load error in an exact map
- [x] Test-first, on a small exact test catalogue or the real one: a loop that closes loads; a declared connection that misses by any amount, a heading that is off by 15°, a second anchor, and a piece type from the other system are each a load error naming the pieces and joints
- [x] Mixing piece types from both systems in one map is a load error
- [x] The track system is chosen in one place, from the map's field: it picks the catalogue and the placement mode, and nothing else in the loader, `Layout`, movement or drawing asks which system a map uses (see [Keeping the systems apart](../spec.md#keeping-the-systems-apart))
- [x] Exact placement and checks are a step before `Layout`: they compute the exact poses, check every connection, then place the pieces in `Layout` with their `double` poses. `Layout` and ADR-0002's check-free mode are unchanged
- [x] `game/src/main.cpp` stops hardcoding `fleischmannCatalog()`: the loader takes the catalogue from the chosen system
- [x] Placed pieces get their `double` poses from the exact ones, so rendering and movement work as for Fleischmann maps
- [x] A test GameMap in `gamemaps/test/` with an exact loop (for example R1-30 × 12) and a `testing-log/` record of it loading and the locomotive running round

## Answer

The map's `"trackSystem"` field (`"fleischmann"` when absent, or `"exact"`) is read in one place, `trackSystem()` in `core/src/track_system.cpp`, which returns the catalogue and a `Placer`. The loader parses pieces into neutral `PieceSpec`s and hands them to the placer; `fleischmann_placement.cpp` is the old check-free code, and `exact_placement.cpp` computes exact poses from one anchor, checks every attach and declared connection by exact equality (errors name pieces and joints), then places pieces in `Layout` at their double poses. A piece type of the other system, a second anchor, `at` in an exact map and `anchor` in a Fleischmann map are load errors. `loadGameMap(text)` and `loadGameMapFile(path)` take the catalogue from the system, so `main.cpp` no longer names one; the catalogue-taking overloads remain for tests. Tests are in `core/tests/exact_loader_tests.cpp`; test map `gamemaps/test/exact-loop.json`, check in `testing-log/001-exact-loop.md` (git-ignored).

Revised after review: every piece but the anchor names its target (`"attach": {"joint": .., "to": {...}}`); the exact placer's old default of "the previous piece's first free joint" is gone (the Fleischmann placer keeps it), and `gamemaps/test/exact-loop.json` and `exact-curved-switch.json` now name their targets. The default map already did. Load errors name the piece (id or index, with its type) and joint: second anchor, `at` in an exact map, a missing `to`, a piece type of the other system, and exact arithmetic that overflows while placing (anchor coefficients too large). An anchor heading outside 0..23, or a number too big for an int (which used to wrap silently), and coefficients beyond 64 bits are `LayoutError`s. Exact number arithmetic uses `__builtin_*_overflow` and guards `INT64_MIN / -1`. The exact placer takes its joints from a table passed in (`trackSystem(name, {catalog, exactJoints})`, `loadGameMap(json, catalog, exactJoints)`), so the loader tests run on the small exact test pieces `XS XC XD XE XT` in `test_catalog.hpp`. The record of the exact loop is `/workspace/testing-log/ticket-05/` (loads; the locomotive runs a lap and is back on p0).
