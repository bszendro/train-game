# 08: Attach defaults in exact-system maps

**What to build:** exact-system maps get Fleischmann's shorthand for `attach`, so a piece that goes on the previous piece's next free joint needs no `attach` at all. A missing `joint` means A. A missing `to` means the first free joint of the previous piece in the file, checking A, B, C… in order. A missing `attach` means both. This is only a shorter way to write the map: every connection is still made by attaching and checked by exact equality, as [ADR-0003](../../../docs/adr/0003-exact-track-system.md) says.

This reverses the review change recorded in [05](05-loader.md#answer), which removed an earlier version of this default from the exact placer. That removal was a review finding, not a design decision, and its reason wasn't recorded. The rule below was settled in a grilling session on 2026-12-20.

**Blocked by:** none

**Status:** resolved

## The rule

- **"Previous" means the piece just before this one in the file,** even if that piece itself attached somewhere else through an explicit `to`.
- **The anchor's joint A is skipped,** as Fleischmann skips A on a piece placed with `at`. The piece after the anchor goes on the anchor's B. Attaching to the anchor's A needs an explicit `to`.
- **A joint counts as free unless an earlier piece's attachment took it.** Connections in the `connections` list are made after all pieces are placed, so they don't count when the default is resolved.
- **No free joint left on the previous piece is a load error** that names both pieces (id or index, with type), e.g. `piece 'g250-3' (G250) has no "to" and the previous piece 4 (BS) has no free joint`.
- **The default is resolved in the exact placer's `Build`** (`core/src/exact_placement.cpp`), using the `taken_` it already keeps. Fleischmann's copy in `Layout::placeAttached` is not touched or shared, so that it can be deleted with the Fleischmann system.

## Acceptance criteria

- [x] Test-first in `core/tests/exact_loader_tests.cpp`, on the small exact test pieces in `test_catalog.hpp`:
  - a piece with no `attach` goes with its A on the previous piece's first free joint
  - `attach` with only `joint`, or with only `to`, takes the other default
  - the piece after the anchor goes on the anchor's B, and an explicit `to` still reaches the anchor's A
  - "previous" is the file's previous piece even when that piece used an explicit `to`
  - a joint taken only by a declared connection still counts as free
  - a previous piece with no free joint is a load error naming both pieces
  - a loop written with the shorthand closes and its declared closing connection is checked exactly
- [x] The placer's error for a missing `to` (now "every piece names the joint it attaches to") is gone. The remaining errors are unchanged: the first piece must be the anchor, and `at` is refused in an exact map
- [x] `gamemaps/default.json` is rewritten with the shorthand:
  - every `attach` the defaults make redundant is removed
  - the second piece, which attaches to the anchor's A, keeps an explicit `to`
  - ids nothing refers to any more are removed
  - it loads with the same layout as before: the same 80 connections, and every piece at the same pose
- [x] `gamemaps/test/exact-loop.json` and `exact-curved-switch.json` use the shorthand where it applies
- [x] [The spec](../spec.md) decision 6 and ADR-0003's Consequences each get a sentence saying a missing attach target defaults to the previous piece's first free joint, and that this is only shorthand
- [x] `GLOSSARY.md` gets **Free joint**: "A joint of a placed piece with no connection yet." _Avoid_: open joint
- [x] Manual check per `docs/agents/manual-testing.md`, recorded in `testing-log/ticket-08/`: the rewritten default map loads, a screenshot of the whole map matches ticket 07's, and the locomotive runs round the outer loop through both crossovers

## Answer

`Build::attach` in `core/src/exact_placement.cpp` defaults `to` through `firstFreeJointBefore`: the previous piece's first joint not taken by an earlier attachment, past the anchor's A, else a load error naming both pieces. `joint` already defaulted to A in the loader. Fleischmann's `Layout::placeAttached` is untouched. Tests are in `core/tests/exact_loader_tests.cpp` (the old "there is no default" test is replaced), with a one-joint test buffer stop `XB` added to `test_catalog.hpp`. Adding tests reordered the test listing and broke CTest discovery: CMake split the JSON listing at the `;` in an exact-catalogue test name, which a `]` in "wrapAngle maps into (-pi, pi]" left unguarded. The `;` in that name is now ", and".

`gamemaps/default.json`, `gamemaps/test/exact-loop.json` and `exact-curved-switch.json` use the shorthand and keep only referenced ids; loaded side by side with the old files they give the same pieces, poses (bit for bit), states and connections. Spec decision 6, ADR-0003 and `GLOSSARY.md` (**Free joint**) are updated. Manual check: `/workspace/testing-log/ticket-08/001-default-map-shorthand.md`.
