# Unit testing

How to build and test the core library. The decisions and the full list of cases to cover are in [Core library unit tests](../../.scratch/train-game-mvp/issues/10-core-unit-tests.md); this page is the working rules.

## 1. Work test-first

Load the `tdd` skill before writing or changing core library code, and work red-green-refactor through the cases listed in the ticket. The core library is everything without SDL or drawing: layout and loader, train movement, camera maths, script parser.

## 2. Build and run

```
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
```

`core_tests` links only against the core library. Unit tests are green before any check in the running app ([manual-testing.md](manual-testing.md)).

## 3. Test with test data, not the catalog

Tests check the code that works with piece types, never the real catalog's values. Build layouts from the shared **test catalog** (`S100` straight, `C90` curve r = 100 turning left, `LC` a line then an arc in one path, `SW` fake two-state piece with a "can't enter" route, `TS` fake switch routed like the real ones, with a drive box, `TSm` its mirror image, `TW` fake three-way switch with two drive boxes, `BS` fake buffer stop), passed to the loader and Layout in place of the built-in catalog. Values that are tuning constants in the game (bogie spacing, pan speeds) are parameters in tests, so retuning breaks no test.

One exception: catalog geometry that a spec defines (joint poses, path segments and lengths, states, drive box positions) may be checked against the real catalog, following the exact track system's spec table (exact joint poses, paths, states, drive boxes, body clearances), in `core/tests/exact_catalog_tests.cpp`. Every other test uses the test catalog. The loader takes a catalog and an exact joint table passed in: `testExactCatalog()` and `testExactJoints()` in `test_catalog.hpp` hold the test catalog's pieces (with their exact joints) and the derived `X` pieces, so loader tests need no real catalog. The loader tests share their helpers (`load`, `withPieces`, `anchor`, `kOrigin`, `requireLoadError`) in `core/tests/loader_helpers.hpp`, which loads on that test catalog. The one test that names real piece types outside `exact_catalog_tests.cpp` is the check that the built-in catalog is the exact one, in `exact_loader_tests.cpp`.

Loader tests use small inline JSON strings written with the test catalog. Shipped `gamemaps/*.json` files are covered by app checks only.

## 4. Compare with the tolerance helpers

Compare doubles with `requireNear(point, point)` and `requireSameAngle(a, b)`: absolute tolerance 1e-6 (mm and radians), angle differences wrapped into (−π, π].
