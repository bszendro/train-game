# 04: The exact system's piece types

**What to build:** the exact system's catalogue in core: G250, R1-30, R1-15, R2-30, R2-15, GK15L/R, W15L/R, DW15, DKW15, X15, BW30L/R and P. Each has exact joints, paths fitted in `double` between them, states, drive boxes and, for the curved switches, a trim. See [the spec](../spec.md#piece-types). The prototype's `CATALOG`, `fit()` and checks in `geometry.py` are the reference.

**Blocked by:** 03

**Status:** resolved

- [x] Every joint exactly as in the spec's table, in the type from 03. Test-first: each joint equals the prototype's value exactly
- [x] Paths as sequences of segments, fitted between the joints like the prototype's `fit()`: line; arc ≈ 949.5 then a 4.4 mm straight for the 15° branches; a straight of D then R1 30° for the curved switches' A→C. Check that every path starts and ends on its joints and is tangent-continuous at every segment boundary
- [x] States and joint naming follow `catalog.cpp`'s conventions: state 0 is A→B, then A→C, A→D; the double slip has "crossing" and "branch"
- [x] Body width 32.8 mm for every piece. Test-first, over every piece type: the neighbour-clearance check and the end-face check from the spec, with the curved switches' B end as the only declared trim (strip 32.8 × 80 mm ahead of B)
- [x] Drive boxes for W15L/R, DW15, DKW15 and BW30L/R: placed clear of every route's body and of the trim strip, like the Fleischmann switches' boxes. This closes the spec's open question 3; record the positions in the spec
- [x] Fleischmann's catalogue and maps are unchanged
- [x] Kept apart from Fleischmann, so either system can be deleted later without untangling (see [Keeping the systems apart](../spec.md#keeping-the-systems-apart)): the exact numbers and the exact catalogue live in their own files (for example `exact.hpp`, `exact_catalog.cpp`), and nothing in `catalog.cpp` or the Fleischmann builders is shared with them
- [x] The catalogue yields ordinary `PieceType`s with `double` geometry, plus a separate table of each type's exact joints. `PieceType`, `Layout`, movement and drawing get no exact-number members
- [x] The trim is a system-neutral `PieceType` feature, like drive boxes: a list of (joint, path) pairs whose body is clipped in the strip ahead of the joint

## Answer

`core/include/train/exact_catalog.hpp` and `core/src/exact_catalog.cpp` hold the exact catalogue, apart from Fleischmann's (`catalog.cpp` is untouched, nothing shared). `exactJoints()` is the table of each type's exact joints, as `ExactPose`s. `exactCatalog()` yields ordinary `PieceType`s: joints and fitted paths in `double` derived from that table, with `fit()`'s arc-line / line-arc fitting ported (the biarc fallback is unused by any piece, so omitted). The body width, 32.8 mm, is `kTrackBodyWidth` in `piece_type.hpp`, shared with drawing. The only shared change is `PieceType::trims`, a list of `Trim{joint, path}`, which the curved switches use for B / A->C. Tests are in `core/tests/exact_catalog_tests.cpp`: joints against the spec table, path endpoints and tangent continuity, states, neighbour clearance and end faces over every type, drive-box clearance. Drive box positions are recorded in the spec's *Piece types* (open question 3 closed); the slip's box is at (125, 40) because 37 would sit within the click slack of A->D's body.
