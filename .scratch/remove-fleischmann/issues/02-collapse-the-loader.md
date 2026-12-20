# 02: One track system: collapse the loader and delete Fleischmann

**Status:** ready-for-agent

**Blocked by:** 01

**What to build:** the exact system is the only system. See [the spec](../spec.md), decisions 1–5 and 7.

- [ ] First, with the code unchanged: `core/tests/loader_tests.cpp` rewritten to an anchor plus `testExactCatalog()`/`testExactJoints()`, every behaviour still covered, duplicates of `exact_loader_tests.cpp` merged, green
- [ ] Deleted: `catalog.hpp`, `catalog.cpp`, `fleischmann_placement.cpp`, `catalog_tests.cpp`, `gamemaps/fleischmann-default.json`; `CMakeLists.txt` updated
- [ ] Removed: `TrackSystem`, `kSystems`, `systemOfPieceType()`, `Placer`, `TrackSystemOverrides`; the loader calls the exact placement directly; tests pass catalog and joint table as plain overrides
- [ ] Removed: reading `"trackSystem"` and `"at"`; the two `"at"`-only tests and the "which system owns a piece type" test deleted
- [ ] `"trackSystem"` removed from `default.json` and every test map
- [ ] Build and all tests green; headless run of `default.json` and one ported map, recorded in `testing-log/`
