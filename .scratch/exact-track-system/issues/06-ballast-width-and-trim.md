# 06: Draw the ballast at the body width, with the curved switches' trim

**What to build:** the game draws every piece's ballast 32.8 mm wide, the body width, instead of `kBallastWidth` = 40 in `game/src/track_draw.cpp`. Exact-system curved switches draw their C ballast trimmed in the strip ahead of B. Otherwise the game shows overlapping corners at every switch and slip end. See [the spec](../spec.md#design-constants) (*Body width* and *End faces*) and the trim detail in [drawings/layout.svg](../drawings/layout.svg).

**Blocked by:** 04, 05

**Status:** resolved

- [x] One width for both track systems: 32.8 mm. Fleischmann's 6164 ends then clear, and its 6170/6171 ends overlap by about 0.3 mm instead of 6.5 mm
- [x] The trim: a piece type's declared trims (from 04) clip its ballast and sleepers in the strip ahead of the joint
- [x] Recheck drive box offsets set against the 40 mm ballast (the 6164's box at 40 mm) and move any that now sit wrong
- [x] Screenshots per `docs/agents/manual-testing.md`, recorded in `testing-log/`: the Fleischmann default GameMap's switches and slip, and an exact-system curved switch at its B end

## Answer

`game/src/track_draw.cpp` draws every piece's ballast at 32.8 mm. A piece type's trims (`PieceType::trims`) now cut the route's ballast, sleepers and rails in the strip ahead of the joint (32.8 x `kTrimStripLength` = 80 mm, a new constant beside `Trim` in `piece_type.hpp`): the trimmed route is drawn as 1 mm quads and every polygon has the strip subtracted. Untrimmed routes keep the plain strokes. The 6164's box stays at 40 mm: it now clears A->D's ballast by 3.7 mm (it only touched it at 40 mm ballast), and the other boxes only gained room, so none moved. No core logic changed, so no new unit tests (drawing is checked in the app). New test map `gamemaps/test/exact-curved-switch.json`. Records: testing-log 151 (Fleischmann default map) and 152 (exact curved switch), copied to /workspace/testing-log/ticket-06/.

Revised after review: the trim cuts the route's ballast and sleepers only, as this ticket asked and as the spec says (*the C route's body is trimmed*; the body is the ballast bed). Rails are drawn whole: they are the track itself, and at the B end C's rails run on their own line beside the neighbour's, not through its rails (record `/workspace/testing-log/review-fixes/152-curved-switch.md`). The body width is the shared `kTrackBodyWidth` in `piece_type.hpp`.
