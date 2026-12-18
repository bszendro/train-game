# 06: Draw the ballast at the body width, with the curved switches' trim

**What to build:** the game draws every piece's ballast 32.8 mm wide, the body width, instead of `kBallastWidth` = 40 in `game/src/track_draw.cpp`. Exact-system curved switches draw their C ballast trimmed in the strip ahead of B. Otherwise the game shows overlapping corners at every switch and slip end. See [the spec](../spec.md#design-constants) (*Body width* and *End faces*) and the trim detail in [drawings/layout.svg](../drawings/layout.svg).

**Blocked by:** 04, 05

**Status:** ready-for-agent

- [ ] One width for both track systems: 32.8 mm. Fleischmann's 6164 ends then clear, and its 6170/6171 ends overlap by about 0.3 mm instead of 6.5 mm
- [ ] The trim: a piece type's declared trims (from 04) clip its ballast and sleepers in the strip ahead of the joint
- [ ] Recheck drive box offsets set against the 40 mm ballast (the 6164's box at 40 mm) and move any that now sit wrong
- [ ] Screenshots per `docs/agents/manual-testing.md`, recorded in `testing-log/`: the Fleischmann default GameMap's switches and slip, and an exact-system curved switch at its B end
