# An exact track system alongside Fleischmann, with joints placed by attachment and checked by equality

**Status:** Accepted; its Fleischmann half (two systems side by side, Fleischmann maps keeping ADR-0002) is superseded by [ADR-0004](0004-fleischmann-retired.md).

Maps on the exact track system place joints by attaching each piece to a joint that is already placed, starting from one anchor piece, and loading checks every connection by exact equality. A mismatch is a load error, so a layout that looks closed is closed, with a gap of exactly 0. This supersedes [ADR-0002](0002-layout-stores-poses-and-connections.md)'s "no gap checks" for exact-system maps only. Fleischmann maps keep ADR-0002's behaviour.

The reason is the [outer-loop research](../../.scratch/outer-loop-gap/research/outer-loop-closure.md): the default GameMap's outer loop misses by 13.106 mm, and that is the real Fleischmann geometry, not a bug. The catalog's own drawings can't all hold for rigid pieces, so Fleischmann's geometry can't close exactly. The fix is a second, invented track system in which every connection is exact by construction. See [the spec](../../.scratch/exact-track-system/spec.md).

## Consequences

- Two track systems side by side. The loader reads a map's track system once, and that picks the catalog and the placement mode (check-free poses, or one anchor with exact checks). Exact numbers stay out of the shared types, so the Fleischmann system can be retired later by deletion, which fully supersedes ADR-0002.
- Joint coordinates are exact numbers `a + b√2 + c√3 + d√6` with rational a, b, c and d, stored as four integers over one global denominator of 8 (eighths of a millimetre). Equality is exact because 1, √2, √3 and √6 are linearly independent over ℚ.
- Every heading is a multiple of 15°, stored as an integer from 0 to 23. Rotations never compound, so one denominator is enough. There is no flex track and no gap filler: a layout that doesn't fit lacks a piece.
- A piece type states its joints exactly. Its paths are fitted between the joints in floating point and are used only for drawing and train movement. They never move a joint.
- One anchor per layout: one piece is placed absolutely, and every other piece attaches one of its joints to a placed joint. Any further connection (a loop closing, say) is declared and checked by equality.
- A piece that doesn't name the joint it attaches, or the joint it attaches to, gets Fleischmann's defaults: its joint A, on the previous piece's first free joint (past the anchor's A). This only shortens the map file: the piece is still attached, and every connection is still checked exactly.
