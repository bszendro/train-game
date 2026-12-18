# Spec: an exact track system

Status: proposal, for review with the drawings in [drawings/](drawings/). Written 2026-12-17, revised 2026-12-18 (7.5° headings, 75° curved-switch crossover; then a 250 mm base length and a 33 mm body width, so that pieces fit side by side at every joint and G50 is gone). Terms follow `GLOSSARY.md`. The geometry, the checks and the drawings all come from [geometry.py](geometry.py), a throwaway stdlib-only script: run `python3 .scratch/exact-track-system/geometry.py`.

## Problem

The default GameMap's outer loop misses by 13.106 mm. The [outer-loop research](../outer-loop-gap/research/outer-loop-closure.md) showed this is the real Fleischmann geometry, not a bug: the catalogue's own drawings can't all hold for rigid pieces. The fix is a second, invented track system in which every connection is exact by construction.

## Decisions

These were agreed in a grilling session on 2026-12-17.

1. **Goal.** A layout that looks closed is closed, with a gap of exactly 0. Loading checks every connection by exact equality, and a mismatch is a load error. This replaces ADR-0002's "no gap checks" for the new system, so a new ADR is needed.
2. **A second track system, alongside Fleischmann.** Fleischmann maps keep loading, gaps and all. The default GameMap moves to the new system once it exists. Retiring Fleischmann is a separate, later decision.
3. **Exact numbers.** Every joint coordinate is `x + y·γ`, where x and y are each `a + b√2 + c√3 + d√6` with rational a, b, c and d, and γ = 2·cos 7.5°. That makes 8 rational coefficients. This set is closed under addition, multiplication, division and rotation by any multiple of 7.5°. Radii and spacings may be irrational, but they are exact values of this form.
4. **Only 7.5° steps.** Every joint heading is one of 48, a multiple of 7.5°. (Until 2026-12-18 this was 15°. It was halved so the curved switches' meeting joint could sit in the middle of the crossover.) Only the curved switches' branch joints (at 22.5° and 52.5°) use the half steps; every other joint is still on a multiple of 15°. There is no flex track, no adjustable straight and no 18°/24.3° piece. If something doesn't fit, the set lacks a piece; there are no gap fillers.
5. **Joints first.** A piece type states its joints exactly. Its paths are fitted between the joints in floating point and are used only for drawing and train movement.
6. **One anchor per layout.** One piece is placed absolutely. Every other piece attaches one of its joints to a joint that is already placed. Any further connection is declared and checked.
7. **Proportions close to Fleischmann**, so the new default layout keeps the footprint and look of `Gleisplan.jpg`. The **base length is 250 mm**, against Fleischmann's 200. It is the length of the only straight (G250), the switches, the counter curves, the double slip and the crossing. Every row fills with G250, and every joint along the rows sits on a 250 mm grid. (Fleischmann's 200 mm pieces turn 18°; at 15°, a 200 mm length can't give a branch offset wide enough for neighbouring pieces to clear. See *Clearance at joints*.)
7a. **Pieces have bodies.** Each piece has a body (its ballast bed) **33 mm** wide, ending square to the track at each joint. The pieces attached to two neighbouring joints of one piece must not overlap, as with real pieces. `geometry.py` checks this for every piece type. Fleischmann's own geometry implies a body of at most about 32.5 mm.
8. **Same topology for the default layout** as today's: two loops joined by a crossover at each end, rows a–e, the double slip, the three-way switch and two buffer-stopped sidings. The footprint may drift a little.
9. **Descriptive piece type IDs** (below). These are not real article numbers. Märklin C was considered as a reference and rejected: it is not a pure 15° system, because its switches are 24.3° and it uses 5.7°/7.5° filler curves. It has the same "almost closes" problem as Fleischmann, only smaller.
10. **Storage.** A coordinate is eight integers over one global denominator. A heading is an integer from 0 to 47 (steps of 7.5°). Floating point is used only for drawing.

## The number system

The field is ℚ(cos 7.5°). It has degree 8 over ℚ, with basis 1, √2, √3, √6, γ, √2γ, √3γ, √6γ, where γ = 2·cos 7.5° = √(2 + 2·cos 15°). Write a number as x + y·γ with x, y in ℚ(√2, √3). Then:
- γ² = 2 + (√2 + √6)/2 lies in ℚ(√2, √3), so a product (x₁ + y₁γ)(x₂ + y₂γ) = (x₁x₂ + y₁y₂γ²) + (x₁y₂ + y₁x₂)γ stays in the set.
- cos 7.5° = γ/2 and sin 7.5° = sin 15°/γ = sin 15°·γ/γ². The cosine and sine of every multiple of 7.5° are built from these by exact rotation.
- Division works too: (x + yγ)⁻¹ = (x − yγ)/(x² − y²γ²), and the denominator lies in ℚ(√2, √3), which inverts with its conjugates. The curved switches need this.

A placed joint's position is the anchor plus a sum of each piece's local joint vectors, each turned once by its piece's rotation. Rotations never compound, because a rotation is just an integer k from 0 to 47. So one global denominator is enough. For this catalogue it is **8**: every local joint, turned by every k, has coefficients in eighths of a millimetre (`geometry.py` checks this). Every joint of every layout is therefore eight integers in units of ⅛ mm, provided the anchor's position is too. Equality is exact, because the eight basis numbers are linearly independent over ℚ, so two numbers are equal exactly when their coefficients are.

## Design constants

| Name | Value | Why |
|---|---|---|
| R1 | 356.5 mm | Fleischmann's R1 (6120) |
| Base length | 250 mm | The straight, switch, counter curve, slip and crossing length. Rows fill with G250 alone |
| Body width | 33 mm | A piece's ballast bed. Neighbours at a joint must clear it (see *Clearance at joints*) |
| Half spacing h | 125 · tan 15° = 125(2 − √3) = 250 − 125√3 ≈ 33.494 mm | The slip's diagonal joints lie at ±125 along the track, and its diagonal is a true straight line at exactly 15° |
| Track spacing D | 2h = 500 − 250√3 ≈ 66.987 mm | Fleischmann uses 63.5 |
| R2 | R1 + D = 1713/2 − 250√3 ≈ 423.487 mm | Concentric with R1, so the loop ends are parallel at spacing D. Fleischmann uses 420 |

**Why D is irrational.** A switch's branch ends half a track spacing to the side (h). A crossing needs its diagonal, from (−125, −h) to (125, h), to be a straight line at 15°, so h/125 = tan 15° = 2 − √3. The switch and the slip must agree on h, so D can't be a round number. The values *along* the rows stay rational (multiples of 250 mm). That matters because parallel rows must have pieces that sum to the same lengths.

**Clearance at joints.** Take a joint that sits h to the side of a neighbouring joint of the same piece and is turned θ from it, as a switch's C is from its B. Square-ended bodies of width w attached at the two joints clear each other when

  h ≥ (w/2)·(1 + cos θ).

The length of the piece doesn't appear: it only decides how sharply the branch must curve to reach h. Here θ = 15° and w = 33, so h must be at least 32.44 mm. With h = 33.494 there is 1.06 mm to spare, and bodies up to 34.07 mm wide would fit. The same bound applies at the slip's ends, A beside C and B beside D. A switch's branch and the slip's half spacing add up to D (row e's switch reaches the slip, and the slip reaches row c's three-way), so both must be at least 32.44 mm: D ≥ 64.9, which means a slip at least 242 mm long. Then 250 is the smallest round length that clears. At that h a 200 mm switch would need a 570 mm branch curve. At 250 mm the branch is the same ≈ 949 arc as the slip's.

| Slip length | h | Widest body that clears |
|---|---|---|
| 200 mm | 26.8 | 27.3 mm, narrower than the game's 30 mm sleepers |
| 250 mm | 33.5 | 34.1 mm |
| Fleischmann 6170 (200 mm, 18°) | 31.7 | 32.5 mm |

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
| BWI | Curved switch, right, for the inner loop | B as a right R1 45° curve; C = the meeting point XP, at −22.5° | A→B arc R1; A→C one arc ≈ 609 (XA) |
| BWO | Curved switch, left, for the outer loop | B as an R2 45° curve; C = XP seen from the outer switch's root, at 52.5° | A→B arc R2; A→C one arc ≈ 301 (XB) |
| P | Buffer stop | A only (drawn 50 mm) | none: a dead end |

The counter curves GK15L/GK15R come in a mirror pair. No single piece can serve both turn directions: a piece that looks the same from both ends would need y/x = tan 7.5°, which is irrational, so such a piece can't put its joint on the rows' rational grid. Fleischmann gets away with one 6138 only because its geometry isn't exact.

**Curved switches.** A crossover between the loops in a loop end spans 75° and is two switches whose branches meet directly:
- **BWI** on the inner loop. Its B carries the loop round on R1 for 45°.
- **BWO** on the outer loop. Its B carries the loop round on R2 for 45°.

The through routes run 7.5° past the meeting line. A first version stopped them at 37.5°, which needed separate R1-7.5 and R2-7.5 curves to fill the loop ends; extending each through route by 7.5° absorbed those curves. The through route is now longer than the branch, which is fine.

Each branch is a **single arc, with no straight**. BWI's branch turns 22.5° with radius XA ≈ 609 mm, and BWO's turns the remaining 52.5° with radius XB ≈ 301 mm. Given that split, the two radii follow from a 2 × 2 linear system, so they are exact; `geometry.py` prints them.

The meeting point XP comes out at 37.0° round, against the 37.5° line halfway through the 75° span. It is 31.5 mm out from R1 and 35.5 mm in from R2, so 47% of the way across. The two branches are 239 and 276 mm long. So the crossover looks nearly symmetric, though it can't be exactly symmetric (see below). The 7.5° grid is what makes this possible. With 15° headings, the turn at the meeting point had to be 15° or 30°:
- 15° puts XP 36% of the way across;
- 30° puts it 58% of the way across;
- 22.5° puts it at 47%.

The sharpest curve is ≈ 301 mm, against R1 = 356.5. See [drawings/limit.svg](drawings/limit.svg) for why nothing short of 90° avoids curves sharper than R1.

The two switches can't be mirror images of each other. A mirror pair meeting at its branches is symmetric about a line, and folding along that line would map the inner switch's R1 route onto the outer switch's route, but that route has to be R2. A fold never changes size. (Fleischmann's mirror-image 6174/6175 only work because its outer loop runs on R1 near the switch.) So BWI and BWO are different shapes, each in one hand only. The east crossover is the west one **turned by 75°** about the loops' centre, and a turn, unlike a mirror, keeps a right switch right. That is why 2 curved switch types are enough for the whole layout.

**Path fitting** (`fit()` in the script). Given two joint poses, the script tries an arc then a straight, then a straight then an arc, solving a 2 × 2 linear system for the radius and length. If neither gives a positive radius and length, it falls back to a biarc. Paths affect only how pieces look and how the train moves along them. They never move a joint.

States, drive boxes and joint naming follow the existing switch conventions in `catalog.cpp`: state 0 is A→B, then A→C and A→D. The double slip's states are "crossing" and "branch". Drive box positions are not designed yet.

## The proposed default layout

See [drawings/layout.svg](drawings/layout.svg). It has 75 pieces and was built counter-clockwise from one anchor: the inner loop's west curved switch, with its root at the origin. Rows, top to bottom: a (y = 2D), b (D), c (0, the inner loop), d (−D, the outer loop), e (−2D). The loop ends are R1 and R2 about a shared centre. Each top row is 8 × G250, as long as `Gleisplan.jpg`'s 10 × 200 mm.

| Where | Pieces (x in mm along the rows) |
|---|---|
| Row c, west → east | BWI (root at 0, curving away west) · W15L to row b 0–250 · 6 × G250 · DW15 (root east) 1750–2000 |
| Inner loop | west: BWI's B + 4 × R1-30 + R1-15. East: R1-30, BWI (entered at B, root 75° up the curve), R1-15, 3 × R1-30 |
| West crossover | BWI's C meets BWO's C. The BWO's root is 75° up the curve |
| East crossover | the west one turned by 75°: BWO with its root at the east end of row d, then its C meets the east BWI's C |
| Outer loop | west: R2-30 below the BWO (to row d), R2-15 + 3 × R2-30 above it. East: BWO's B + R2-15 + 4 × R2-30 |
| Row d, west → east | W15R to row e 0–250 · 5 × G250 · DKW15 1500–1750 · G250 |
| Row b | GK15L from row c 250–500 · W15L to row a 500–750 · 3 × G250 · GK15R into DW15's D 1500–1750 |
| Row a | GK15L from row b 750–1000 · 2 × G250 · GK15L curving up 1500–1750 · P |
| Row e | GK15R from row d 250–500 · 3 × G250 · W15L into the slip's C 1250–1500 · 2 × G250 · P |

**Checked exactly** by `geometry.py`. All 80 connections are exact, there are no open joints, and the global denominator is 8. The six declared connections each show a gap of exactly 0:
- the inner loop closing (back at the anchor)
- the outer loop closing at the west BWO
- the east crossover
- the slip's D to the three-way's C
- row b's counter curve to the three-way's D
- row e's switch to the slip's C

These are the very places where today's map has its 13.106, 8.4, 0.9 and 0.3 mm gaps.

**Changes from today's map, all within the agreed topology:**
- Row c's diagonal switch (6171 on the 6170 branch) becomes a counter curve to row b, then a switch on row b to row a. The track graph is the same, but now every row lies exactly on the D grid. In Fleischmann's version row a is not on the grid.
- Each crossover spans 75° of its loop end, where Fleischmann's spans about 72°. At the west end the inner switch sits at row c; at the east end the outer switch sits at row d (the turned copy), where in `Gleisplan.jpg` both ends have the inner switch at the row. The track graph is the same: each end joins the two loops once.
- The base length is 250 mm, against Fleischmann's 200 (see decision 7), so the station rows have fewer, longer pieces.
- The footprint is about 2850 × 915 mm of track centrelines plus ballast, against 2880 × 950.

## Open questions

1. **The crossover curve**, ≈ 301 mm in BWO, is sharper than R1 (356.5). This is accepted for a compact 75° crossover built from single arcs with its meeting joint in the middle. A 90° crossover would allow exactly R1.
2. **G50.** Resolved 2026-12-18 by the 250 mm base length: every row fills with G250, and G50, G200 and G100 are gone from the catalogue. (A 200 mm slip was tried first. It also filled the rows, but it cut h to 26.8 mm, too little for neighbouring pieces to clear at the switch and slip ends.) A half-length G125 can be added if a layout needs one.
3. **Drive boxes** for the new switches and the slip are not placed yet.

## Follow-ups (tickets, after review)

- An ADR for the exact track system, superseding ADR-0002's "no gap checks" for maps in that system.
- `GLOSSARY.md`: add *track system* and *anchor piece*. Piece type IDs are no longer always Fleischmann numbers.
- Core: an exact number type for ℚ(cos 7.5°), eight integer coefficients over 8, with overflow checks and exact division, built test-first with the `tdd` skill. Exact joint poses (position plus a heading index) for the new catalogue, with paths fitted in `double`.
- The catalogue: the new piece types, with drive boxes.
- The loader: map format support for one anchor plus exact connection checks, with a mismatch as a load error. It has to tell which track system a map uses.
- The game's drawn ballast: draw it 33 mm wide, the body width, instead of `kBallastWidth` = 40 in `game/src/track_draw.cpp`. Otherwise the game shows overlapping corners at every switch and slip end. One width for both track systems: Fleischmann's 6164 ends clear at 33 mm, and its 6170/6171 ends overlap by about 0.5 mm, against 6.5 mm today. Recheck drive box offsets that were set against the 40 mm ballast (the 6164's box at 40 mm). Check with screenshots per `docs/agents/manual-testing.md`. Do this after the catalogue and loader, or with the new default GameMap.
- A new default GameMap built from this layout, then a manual check per `docs/agents/manual-testing.md`.
