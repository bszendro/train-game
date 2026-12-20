# Spec: an exact track system

Settled in grilling sessions on 2026-12-17 and 2026-12-18, with the drawings in [drawings/](drawings/). The build tickets are in `issues/`, numbered in dependency order. Work the frontier: any ticket whose blockers are all done. Revised on 2026-12-18 three times:
- 7.5° headings and a 75° curved-switch crossover;
- a 250 mm base length and a body width, so that pieces fit side by side at every joint, and G50 is gone;
- Fleischmann-style curved switches (BW30L/BW30R) and an east crossover that mirrors the west one, as in `Gleisplan.jpg`. That brought headings back to 15°, the body width to 32.8 mm, and a rule that every end of a piece is clean (*End faces*).

Terms follow `GLOSSARY.md`. The geometry, the checks and the drawings all come from [geometry.py](geometry.py), a throwaway stdlib-only script: run `python3 .scratch/exact-track-system/geometry.py`.

## Problem

The default GameMap's outer loop misses by 13.106 mm. The [outer-loop research](../outer-loop-gap/research/outer-loop-closure.md) showed this is the real Fleischmann geometry, not a bug: the catalog's own drawings can't all hold for rigid pieces. The fix is a second, invented track system in which every connection is exact by construction.

## Decisions

These were agreed in grilling sessions on 2026-12-17 and 2026-12-18.

1. **Goal.** A layout that looks closed is closed, with a gap of exactly 0. Loading checks every connection by exact equality, and a mismatch is a load error. This replaces ADR-0002's "no gap checks" for the new system, so a new ADR is needed.
2. **A second track system, alongside Fleischmann.** Fleischmann maps keep loading, gaps and all. The default GameMap moves to the new system once it exists. Retiring Fleischmann is a separate, later decision.
3. **Exact numbers.** Every joint coordinate is `a + b√2 + c√3 + d√6` with rational a, b, c and d. This set is closed under addition, multiplication, division and rotation by any multiple of 15°. Radii and spacings may be irrational, but they are exact values of this form.
4. **Only 15° steps.** Every joint heading is one of 24, a multiple of 15°. (For part of 2026-12-18 this was 7.5°, for the first curved switches' meeting joint. The Fleischmann-style switches don't need it.) There is no flex track, no adjustable straight and no 18°/24.3° piece. If something doesn't fit, the set lacks a piece; there are no gap fillers.
5. **Joints first.** A piece type states its joints exactly. Its paths are fitted between the joints in floating point and are used only for drawing and train movement.
6. **One anchor per layout.** One piece is placed absolutely. Every other piece attaches one of its joints to a joint that is already placed. Any further connection is declared and checked. A piece that doesn't name its attachment uses defaults: its joint A, on the previous piece's first free joint (past the anchor's A). This is only shorthand in the map file (ticket 08).
7. **Proportions close to Fleischmann**, so the new default layout keeps the footprint and look of `Gleisplan.jpg`. The **base length is 250 mm**, against Fleischmann's 200. It is the length of the only straight (G250), the switches, the counter curves, the double slip and the crossing. Every row fills with G250, and every joint along the rows sits on a 250 mm grid. (Fleischmann's 200 mm pieces turn 18°; at 15°, a 200 mm length can't give a branch offset wide enough for neighbouring pieces to clear. See *Clearance at joints*.)
7a. **Pieces have bodies.** Each piece has a body (its ballast bed) **32.8 mm** wide, the same for every piece, ending square to the track at each joint. Two rules apply, and `geometry.py` checks both for every piece type:
   - The pieces attached to two neighbouring joints of one piece must not overlap, as with real pieces (*Clearance at joints*).
   - Each end of a piece is clean. Its end face must be clear of the bodies of the piece's other routes, so the piece attached there fits against it. The one exception is the curved switches' B end (*End faces*).

   Fleischmann's own geometry implies a body of at most about 32.5 mm.
8. **Same topology for the default layout** as today's: two loops joined by a crossover at each end, rows a–e, the double slip, the three-way switch and two buffer-stopped sidings. The footprint may drift a little.
8a. **The east crossover mirrors the west one** about the layout's vertical centre line, as in `Gleisplan.jpg`. Both ends are built from the same two curved switch types, one left and one right.
9. **Descriptive piece type IDs** (below). These are not real article numbers. Märklin C was considered as a reference and rejected: it is not a pure 15° system, because its switches are 24.3° and it uses 5.7°/7.5° filler curves. It has the same "almost closes" problem as Fleischmann, only smaller.
10. **Storage.** A coordinate is four integers over one global denominator, **8**: coefficients are in eighths of a millimetre (see *The number system*). A heading is an integer from 0 to 23 (steps of 15°). Floating point is used only for drawing.

## The number system

The field is ℚ(√2, √3), of degree 4 over ℚ, with basis 1, √2, √3, √6. It holds cos 15° = (√6 + √2)/4 and sin 15° = (√6 − √2)/4, so the cosine and sine of every multiple of 15° are built from these by exact rotation. Division works too: multiplying by the three conjugates (flip the sign of √2, of √3, or of both) makes the denominator rational. In storage, a quotient must land back on the global denominator's grid; one that doesn't is an error.

A placed joint's position is the anchor plus a sum of each piece's local joint vectors, each turned once by its piece's rotation. Rotations never compound, because a rotation is just an integer k from 0 to 23. So one global denominator is enough. It is **8**: every catalog joint, turned to each of the 24 headings, has coefficients in eighths of a millimetre (`geometry.py` checks this), so every joint of every layout does too, provided the anchor's position does. R1-15 and R2-15 need eighths as they stand, and the 30° curves and curved switches need them at some headings. The default layout happens to stay on quarters. Equality is exact, because 1, √2, √3 and √6 are linearly independent over ℚ, so two numbers are equal exactly when their coefficients are.

## Design constants

| Name | Value | Why |
|---|---|---|
| R1 | 356.5 mm | Fleischmann's R1 (6120) |
| Base length | 250 mm | The straight, switch, counter curve, slip and crossing length. Rows fill with G250 alone |
| Body width | 32.8 mm | A piece's ballast bed. Neighbours at a joint must clear it, and so must a piece's own end faces (see below) |
| Half spacing h | 125 · tan 15° = 125(2 − √3) = 250 − 125√3 ≈ 33.494 mm | The slip's diagonal joints lie at ±125 along the track, and its diagonal is a true straight line at exactly 15° |
| Track spacing D | 2h = 500 − 250√3 ≈ 66.987 mm | Fleischmann uses 63.5 |
| R2 | R1 + D = 1713/2 − 250√3 ≈ 423.487 mm | Concentric with R1, so the loop ends are parallel at spacing D, except where the outer loop runs through a curved switch. Fleischmann uses 420 |

**Why D is irrational.** A switch's branch ends half a track spacing to the side (h). A crossing needs its diagonal, from (−125, −h) to (125, h), to be a straight line at 15°, so h/125 = tan 15° = 2 − √3. The switch and the slip must agree on h, so D can't be a round number. The values *along* the rows stay rational (multiples of 250 mm). That matters because parallel rows must have pieces that sum to the same lengths.

**Clearance at joints.** Take a joint that sits h to the side of a neighbouring joint of the same piece and is turned θ from it, as a switch's C is from its B. Square-ended bodies of width w attached at the two joints clear each other when

  h ≥ (w/2)·(1 + cos θ).

The length of the piece doesn't appear: it only decides how sharply the branch must curve to reach h. Here θ = 15° and w = 32.8, so h must be at least 32.24 mm. With h = 33.494 there is 1.25 mm to spare, and bodies up to 34.07 mm wide would fit. The same bound applies at the slip's ends, A beside C and B beside D. A switch's branch and the slip's half spacing add up to D (row e's switch reaches the slip, and the slip reaches row c's three-way), so both must be at least 32.24 mm: D ≥ 64.5, which means a slip at least 241 mm long. Then 250 is the smallest round length that clears. At that h a 200 mm switch would need a 570 mm branch curve. At 250 mm the branch is the same ≈ 949 arc as the slip's.

| Slip length | h | Widest body that clears |
|---|---|---|
| 200 mm | 26.8 | 27.3 mm, narrower than the game's 30 mm sleepers |
| 250 mm | 33.5 | 34.1 mm |
| Fleischmann 6170 (200 mm, 18°) | 31.7 | 32.5 mm |

**End faces.** A piece's body ends square at each joint. That end face must be clear of the bodies of the piece's other routes, so that whatever is attached there fits against a clean end. At 33 mm the standard switches, the three-way, the slip and the crossing missed this by 0.09 mm at their straight ends, where the branch's body still crosses the end face. That is why the body width is 32.8 mm: they now clear by 0.11 mm. The curved switches' C ends clear by 44 mm.

The one exception is the curved switches' **B end**. A curved switch's two routes are the same R1 circle, the second moved D along the rows, so their bodies only part about 34° round, and B is at 30°. No split of the 60° crossover on the 15° (or 7.5°) grid clears both ends, and a 35°/25° split would need 5° headings. So the C route's body is **trimmed** where it enters the strip ahead of B: a strip as wide as the body and 80 mm long, where the piece attached at B goes. Fleischmann's 6174/6175 have the same shape (C is B moved 63.5 mm along the root's axis), so their bodies must do the same. The trim is at most 4.3 mm deep and ends 36 mm past B. Any plain piece attached at B, a straight or a curve bending away from C, fits in the strip. A piece type declares its trims, and `geometry.py` checks:
- every end face that its other routes' bodies cross is a declared trim, and every declared trim is needed;
- in a layout, the piece attached at a trimmed joint stays inside the strip on the trimmed side.

See the detail in [drawings/layout.svg](drawings/layout.svg).

## Piece types

Each piece type has its own local frame. Joint A is at the origin, and the track enters A heading east (0°). A joint's heading points **out** of the piece, as in `catalog.cpp`. Coordinates are in mm, with y up.

| ID | Kind | Exact joints: position, heading out | Paths (fitted) |
|---|---|---|---|
| G250 | Straight | A (0, 0) 180°; B (250, 0) 0° | line |
| R1-30 | Curve R1, 30° | B (713/4, 713/2 − (713/4)√3) 30° | arc 356.5 |
| R1-15 | Curve R1, 15° | B ((713/8)(√6 − √2), 713/2 − (713/8)(√2 + √6)) 15° | arc 356.5 |
| R2-30 | Curve R2, 30° | B (1713/4 − 125√3, 2463/2 − (2713/4)√3) 30° | arc ≈ 423.5 |
| R2-15 | Curve R2, 15° | B (−(3213/8)√2 + (2213/8)√6, 1713/2 − (213/8)√2 − 250√3 − (1213/8)√6) 15° | arc ≈ 423.5 |
| GK15L / GK15R | Counter curve | B (250, ±h) ±15° | arc ≈ 949, then a 4.4 mm straight |
| W15L / W15R | Standard switch | B (250, 0) 0°; C (250, ±h) ±15° | A→B line; A→C arc ≈ 949, then straight |
| DW15 | Three-way switch | B (250, 0) 0°; C (250, h) 15°; D (250, −h) −15° | as W15L and W15R combined |
| DKW15 | Double slip | B (250, 0) 0°; C (0, −h) 195°; D (250, h) 15° | A→B and C→D lines. Slips A→D and C→B: arc ≈ 949, then straight |
| X15 | Crossing | as DKW15 | A→B and C→D only |
| BW30L / BW30R | Curved switch | B (713/4, ±(713/2 − (713/4)√3)) ±30°, as R1-30; C = B + (D, 0): (2713/4 − 250√3, ±(713/2 − (713/4)√3)) ±30° | A→B arc R1; A→C a straight of D, then arc R1. C's body is trimmed ahead of B |
| P | Buffer stop | A only (drawn 50 mm) | none: a dead end |

The default layout uses neither R1-15 nor R2-15. They stay in the catalog for other layouts.

The counter curves GK15L/GK15R come in a mirror pair. No single piece can serve both turn directions: a piece that looks the same from both ends would need y/x = tan 7.5°, which is irrational, so such a piece can't put its joint on the rows' rational grid. Fleischmann gets away with one 6138 only because its geometry isn't exact.

**Curved switches.** These are built Fleischmann's way: BW30L and BW30R are mirror images. A→B is an R1 arc through 30°. A→C is a straight of D, then the same R1 arc, so C is B moved D along the root's axis. A crossover between the loops spans 60° of a loop end and is two of them, one of each hand:
- **The inner switch** sits on the inner loop, its root at the end of row c, root to root with row c's last piece. B carries the inner loop round.
- **The outer switch** sits 60° up the outer loop, its root pointing up. Its B is joined to the inner switch's C, and the outer loop runs through its C route.

So the crossover route is a straight of D, then R1 through 60°: the inner R1 circle moved D along the rows. The outer loop's end is R2-30 from the row, the outer switch's C route, R1-30 to the 90° point, then R2 again. With 30° switches and a straight of exactly D, that outer loop meets the row and passes the 90° point exactly where the concentric R2 loop does. So only the stretch from 30° to 90° leaves the R2 circle, and the rows and the top rows stay on their grid. Through that stretch the outer loop is at least 58.0 mm outside R1, against D = 67.0 for the concentric loop. It is closest at the outer switch's root.

Every crossover curve is R1. The east crossover is the west one mirrored about the vertical centre line, which swaps left for right, so each end uses one BW30L and one BW30R. With Fleischmann's 36° the same arrangement misses the row by about 9 mm, which is part of where today's gaps come from.

**Path fitting** (`fit()` in the script). Given two joint poses, the script tries an arc then a straight, then a straight then an arc, solving a 2 × 2 linear system for the radius and length. Every piece type's paths fit one of these. Paths affect only how pieces look and how the train moves along them. They never move a joint.

States, drive boxes and joint naming follow the existing switch conventions in `catalog.cpp`: state 0 is A→B, then A→C and A→D. The double slip's states are "crossing" and "branch". Drive boxes (decided in ticket 04; Fleischmann's conventions, in the piece's local frame, centre in mm) are 50 × 14 mm and lie clear of every route's body and of the trim strip by more than the 4 mm click slack:

| Piece | Box centre | Selects | Body edge to box |
|---|---|---|---|
| W15L / W15R | (60, −37) / (60, 37): beside the root half, away from the branch | A→C | 13.6 mm |
| DW15 | (60, 37) selects A→C (left); (60, −37) selects A→D (right) | | 9.7 mm |
| DKW15 | (125, 40): the middle, on D's side. At 37 it would be within the click slack of A→D's body | "branch" | 4.4 mm |
| BW30L / BW30R | (65.91, −31.44) / (65.91, 31.44): 37 mm outside the A→B arc, 60 mm along it from A | A→C | 4.6 mm |

The box clearance also leaves the neighbouring track row (67 mm away) clear of the slip's box (its outer edge stops 3.6 mm short of the neighbour's body).

## The proposed default layout

See [drawings/layout.svg](drawings/layout.svg). It has 75 pieces and was built counter-clockwise from one anchor: the inner loop's west curved switch, with its root at the origin. Rows, top to bottom: a (y = 2D), b (D), c (0, the inner loop), d (−D, the outer loop), e (−2D). The loop ends are R1 and R2 about a shared centre, except where the outer loop runs through a curved switch. Each top row is 8 × G250, as long as `Gleisplan.jpg`'s 10 × 200 mm.

| Where | Pieces (x in mm along the rows) |
|---|---|
| Row c, west → east | BW30R (root at 0, curving away west) · W15L to row b 0–250 · 6 × G250 · DW15 (root east) 1750–2000 · BW30L (root at 2000, curving away east) |
| Inner loop | west: BW30R's B + 5 × R1-30. East: BW30L's B + 5 × R1-30 |
| West crossover | BW30R's C meets the B of a BW30L whose root is 60° up the outer loop |
| East crossover | the west one mirrored: BW30L's C meets the B of a BW30R 60° up the outer loop |
| Outer loop | west, from row d: R2-30 · BW30L (through C) · R1-30 · 3 × R2-30. East: the mirror image |
| Row d, west → east | W15R to row e 0–250 · 5 × G250 · DKW15 1500–1750 · G250 |
| Row b | GK15L from row c 250–500 · W15L to row a 500–750 · 3 × G250 · GK15R into DW15's D 1500–1750 |
| Row a | GK15L from row b 750–1000 · 2 × G250 · GK15L curving up 1500–1750 · P |
| Row e | GK15R from row d 250–500 · 3 × G250 · W15L into the slip's C 1250–1500 · 2 × G250 · P |

**Checked exactly** by `geometry.py`. All 80 connections are exact, there are no open joints, and every joint is in quarters of a millimetre, within the global denominator of 8. The six declared connections each show a gap of exactly 0:
- the inner loop closing (back at the anchor)
- the outer loop closing at the west outer switch's root
- the east crossover
- the slip's D to the three-way's C
- row b's counter curve to the three-way's D
- row e's switch to the slip's C

These are the very places where today's map has its 13.106, 8.4, 0.9 and 0.3 mm gaps.

**Also checked** in the layout, with bodies 32.8 mm wide:
- The pieces attached at two joints of one piece clear each other: by 1.25 mm at the standard switches and the slip, and by 5.2 mm at the curved switches.
- The pieces attached at the curved switches' B ends stay inside the trim strip.
- The outer loop stays at least 58.0 mm outside R1.

**Changes from today's map, all within the agreed topology:**
- Row c's diagonal switch (6171 on the 6170 branch) becomes a counter curve to row b, then a switch on row b to row a. The track graph is the same, but now every row lies exactly on the D grid. In Fleischmann's version row a is not on the grid.
- Each crossover spans 60° of its loop end, where Fleischmann's spans 72°. As in `Gleisplan.jpg`, the inner switch sits at the row at both ends and the east end mirrors the west.
- The base length is 250 mm, against Fleischmann's 200 (see decision 7), so the station rows have fewer, longer pieces.
- The footprint is about 2850 × 915 mm of track centrelines plus ballast, against 2880 × 950.

## Keeping the systems apart

Fleischmann may be retired later (decision 2), so the two systems must stay separable, with no branches to unpick:
- **Exact numbers stay out of the shared types.** The exact numbers and the exact catalog live in their own files. The catalog yields ordinary `PieceType`s with `double` geometry plus a separate table of exact joints. `PieceType`, `Layout`, movement and drawing never learn which system a map uses.
- **One switch point.** The loader reads the map's track system once, and that picks the catalog and the placement mode: check-free poses (ADR-0002) or one anchor with exact checks. No other code branches on the system.
- **Shared features are system-neutral.** Paths as segment sequences, drive boxes, the trim and the body width work the same for both.

**Retiring Fleischmann** is then a deletion: `fleischmannCatalog()` and its builders in `core/src/catalog.cpp`, `core/tests/catalog_tests.cpp`, the Fleischmann maps in `gamemaps/`, the check-free placement mode, and the track-system field's Fleischmann value. ADR-0002 is then fully superseded.

## Open questions

1. **The crossover curve.** Resolved 2026-12-18: the Fleischmann-style curved switches use R1 throughout, and the ≈ 301 mm curve of the earlier BWO is gone.
2. **G50.** Resolved 2026-12-18 by the 250 mm base length: every row fills with G250, and G50, G200 and G100 are gone from the catalog. (A 200 mm slip was tried first. It also filled the rows, but it cut h to 26.8 mm, too little for neighbouring pieces to clear at the switch and slip ends.) A half-length G125 can be added if a layout needs one.
3. **Drive boxes** for the new switches and the slip. Resolved 2026-12-18 (ticket 04): see the table in *Piece types*.

## Tickets

1. [ADR for the exact track system](issues/01-adr-exact-track-system.md)
2. [Glossary terms for the exact track system](issues/02-glossary-terms.md)
3. [Exact numbers and exact joint poses in core](issues/03-exact-numbers-and-poses.md)
4. [The exact system's piece types](issues/04-exact-catalog.md)
5. [Loading exact-system GameMaps](issues/05-loader.md)
6. [Draw the ballast at the body width, with the curved switches' trim](issues/06-ballast-width-and-trim.md)
7. [The new default GameMap on the exact system](issues/07-default-gamemap.md)
8. [Attach defaults in exact-system maps](issues/08-attach-defaults.md)
