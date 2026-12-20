# Spec: retire the Fleischmann track system

Settled in a grilling session on 2026-12-20. The build tickets are in `issues/`, numbered in dependency order. Terms follow `GLOSSARY.md`.

## Problem

The exact track system ([ADR-0003](../../docs/adr/0003-exact-track-system.md), [spec](../exact-track-system/spec.md)) is merged and is the default GameMap's system. Fleischmann was kept alongside it only so it could be retired later by deletion. That time is now: the exact system is the only one, and the code that chooses between systems goes too.

## Decisions

1. **Delete outright, no deprecation.** `core/include/train/catalog.hpp`, `core/src/catalog.cpp`, `core/src/fleischmann_placement.cpp`, `core/tests/catalog_tests.cpp` and `gamemaps/fleischmann-default.json` are deleted. Git history keeps the old geometry.
2. **Collapse the track-system abstraction.** `TrackSystem`, the `kSystems` registry, `systemOfPieceType()`, the `Placer` virtual interface and `TrackSystemOverrides` go (`track_system.hpp/.cpp`, `placement.hpp`). The loader calls the exact placement directly. Tests pass the catalog and the exact joint table as plain overrides (`testExactCatalog()`, `testExactJoints()`).
3. **`"trackSystem"` is no longer read**, and is removed from every map. `"format"` stays 1. A leftover Fleischmann map fails on its first piece with "unknown piece type '6101'" (or similar); no special error.
4. **`"at"` is removed** from `PieceSpec` and the loader. No special error for a map that still uses it: it fails as a first piece without an anchor, or on its piece type.
5. **Names keep `exact_`.** `ExactNumber`, `ExactPose`, `exactCatalog()`, `exact_catalog.hpp` and the rest are not renamed.
6. **Test maps: port by feature, not shape.** Ported to the exact catalog: `broken-json`, `broken-piece-type`, `broken-joint-twice`, `r1-oval`, `buffer-stop` (P), `curved-switches` (BW30L/R), `standard-switches` (W15L/R), `three-way-switch` (DW15), `double-slip` and `double-slip-diagonal` (DKW15). Deleted: `outer-loop` (it only showed the Fleischmann gap) and `wide-oval`. Each ported map gets a headless check and a new `testing-log/` record; broken maps show their expected error. Old `testing-log/` records stay as history.
7. **Loader tests are rewritten, not dropped.** The `"at"`-based cases in `core/tests/loader_tests.cpp` move to an anchor plus the test exact catalog; every behaviour they cover today stays covered (ids, attach defaults, train start, states, buffer stop, error messages). Duplicates of `exact_loader_tests.cpp` are merged. The two `"at"`-only tests ("a first piece without at", "a piece with both at and attach") are deleted. This is a refactor of existing tests: they pass before and after.
8. **Docs.** A new ADR-0004 records the retirement (catalog and placer deleted, abstraction collapsed, `"trackSystem"` and `"at"` dropped). ADR-0002 gets a status line "Superseded by ADR-0003 and ADR-0004"; ADR-0003 gets one saying its Fleischmann half is superseded by ADR-0004. The glossary loses **Track system**, and **Piece type** drops the Fleischmann numbers. `docs/agents/unit-testing.md` and the comment in `gamemaps/default.json` are updated.
9. **History stays.** The older `.scratch/` specs and research (`train-game-mvp`, `curved-switches`, `station-tracks`, `outer-loop-gap`, `exact-track-system`) are not edited.
10. **Delivery.** Branch `remove-fleischmann`, one commit per ticket, build and all tests green at every commit, merged into `main` with a merge commit after the user approves.

## Out of scope

- Renaming `exact_*` code.
- A new map format version.
- Wagons, new piece types, layout changes to `default.json`.
