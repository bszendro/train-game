# 02: One track system: collapse the loader and delete Fleischmann

**Status:** resolved

**Blocked by:** 01

**What to build:** the exact system is the only system. See [the spec](../spec.md), decisions 1–5 and 7.

- [x] First, with the code unchanged: `core/tests/loader_tests.cpp` rewritten to an anchor plus `testExactCatalog()`/`testExactJoints()`, every behaviour still covered, duplicates of `exact_loader_tests.cpp` merged, green
- [x] Deleted: `catalog.hpp`, `catalog.cpp`, `fleischmann_placement.cpp`, `catalog_tests.cpp`, `gamemaps/fleischmann-default.json`; `CMakeLists.txt` updated
- [x] Removed: `TrackSystem`, `kSystems`, `systemOfPieceType()`, `Placer`, `TrackSystemOverrides`; the loader calls the exact placement directly; tests pass catalog and joint table as plain overrides
- [x] Removed: reading `"trackSystem"` and `"at"`; the two `"at"`-only tests and the "which system owns a piece type" test deleted
- [x] `"trackSystem"` removed from `default.json` and every test map
- [x] Build and all tests green; headless run of `default.json` and one ported map, recorded in `testing-log/`

## Answer

`loadGameMap`/`loadGameMapFile` take either nothing (the exact catalog and `exactJoints()`) or a catalog plus an exact joint table; the catalog-only overloads are gone. `core/src/gamemap.cpp` checks the piece type against the catalog and calls `placeExactly()` (`core/src/placement.hpp`, `core/src/exact_placement.cpp`), which replaces the `Placer` class. `"trackSystem"` and `"at"` are not read: a leftover `"at"` piece first in a map fails with "first piece must use 'anchor'", and an old Fleischmann map fails on its first piece type ("unknown piece type '6171'" for the old default). Deleted: `catalog.hpp/.cpp`, `fleischmann_placement.cpp`, `track_system.hpp/.cpp`, `catalog_tests.cpp`, `gamemaps/fleischmann-default.json`.

Tests, first against the unchanged code: `testExactJoints()` gained the exact joints of `testCatalog()`'s pieces (S100, C90, LC, SW, TS, TSm, TW, BS), and `testExactCatalog()` now holds those pieces as they are (paths, states, drive boxes) beside the derived X pieces, so `core/tests/loader_tests.cpp` keeps its pieces and expected values with an anchor in place of `"at"`. The flipDriveBox test loads one anchored piece per map, and gained a case for an attached piece; the "connections array" check moved to a four-C90 ring. Merged as duplicates of `exact_loader_tests.cpp`: "a default target that cannot be resolved" ("previous piece with no free joint") and "a joint connected twice" ("a joint taken only by a declared connection"). Then deleted: the two `"at"`-only tests, "an unknown track system", "a piece type from the other system" and "an anchor in a Fleischmann map"; added "the built-in catalog is the exact one: a Fleischmann piece type is unknown" (G250 loads, 6101 is unknown). 182 tests, all green.

`"trackSystem"` is removed from `default.json` and every test map. Code comments that named the Fleischmann catalog are updated; docs are left to ticket 03. Manual checks: `/workspace/testing-log/169-default-map-one-system.md`, `/workspace/testing-log/170-r1-oval-one-system.md`, `/workspace/testing-log/171-leftover-fleischmann-map.md`.
