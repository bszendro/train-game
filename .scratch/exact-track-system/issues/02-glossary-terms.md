# 02: Glossary terms for the exact track system

**What to build:** `GLOSSARY.md` gains the terms the exact track system introduces, and the piece type entry no longer implies every ID is a Fleischmann number. See [the spec](../spec.md#decisions), decisions 2, 6 and 7a, and [End faces](../spec.md#design-constants).

**Blocked by:** none

**Status:** ready-for-agent

- [ ] *Track system*: a catalogue of piece types with its own geometry rules: Fleischmann (real numbers, gaps allowed) or the exact system (every connection exact). Each GameMap uses one
- [ ] *Anchor piece*: the one placed piece in an exact-system layout that has an absolute pose; every other piece is placed by attaching one of its joints to a placed joint
- [ ] *Trim*: the part of a piece's body cut away in the strip ahead of one of its joints, where the piece attached there goes (the curved switches' B end; see [End faces](../spec.md#design-constants))
- [ ] *Body*: a piece's ballast bed, 32.8 mm wide in the exact system, ending square at each joint
- [ ] *Piece type*: IDs are Fleischmann numbers (6101, 6120) or descriptive exact-system IDs (G250, BW30L)
- [ ] Follows `docs/agents/domain.md` (avoid-lists, one definition per term)
