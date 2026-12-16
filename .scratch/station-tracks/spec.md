# Station tracks: the rest of Gleisplan.jpg

Settled in a grilling session on 2026-12-16. Terms follow `GLOSSARY.md`. The build tickets are in `issues/`, numbered in dependency order. Work the frontier: any ticket whose blockers are all done.

## Goal

At the end of this effort, the default GameMap has the whole of `Gleisplan.jpg`: both loops and their crossovers, plus the station and siding tracks on the bottom side. That means the new piece types 6114, 6116, 6138, 6157, 6164, 6170 and 6171 (6103 already exists). Every switch behaves as a **spring switch**. The player throws every switch, including the 6157 and the 6164, by clicking its drive box.

## Scope

- In scope:
  - The piece types listed above, with their look and behaviour.
  - Spring-switch behaviour for all switches, including the existing 6174/6175.
  - A per-placed-piece drive-box side flip.
  - The default GameMap.
- Out of scope, for later:
  - Uncoupling. The 6114 is a plain straight.
  - Custom filler pieces to close the gaps (see [the gap research](../outer-loop-gap/research/outer-loop-closure.md#decision-2026-12-16-custom-filler-pieces)).
  - Reversing the locomotive, and wagons.
  - A 6107 extender on the diagonal 6171.
  - The real 6170/6171 frog angle (12°) and any transition curves.

## Background: the rows of the plan

The bottom side of `Gleisplan.jpg` has five parallel rows, named **a–e** from top (inside the loops) to bottom (outside):

| Row | What it is | Pieces, west to east |
|---|---|---|
| a | siding, dead end | (from the diagonal 6171's straight) 6138, 6114, 4 × 6101, 6138 curving up (toward the loops' inside), 6116 |
| b | siding into the 6157 | (from the diagonal 6171's branch) 6114, 5 × 6101, 6103, 6138 into the 6157's right branch (D) |
| c | inner loop, bottom row | 6170, 6114, 7 × 6101, 6114, 6157 (2000 mm) |
| d | outer loop, bottom row | 6171, 6114, 6 × 6101, 6114, 6164, 6101 (2000 mm) |
| e | siding, dead end | (from row d's 6171 branch) 6138, 4 × 6101, 6103, 6114, 6170, 6103, 6103, 6101, 6116 |

The links between the rows:
- Row c's 6170 branches toward row a/b. A **6171 on the diagonal** (its root on the 6170's C) goes two ways: its branch curves back to row b, and its straight continues at 18° into row a's first 6138.
- Row d's 6171 branches toward row e.
- Row e's 6170 branches into the 6164's diagonal (joint C).
- The 6164's other diagonal end (D) meets the 6157's left branch (C). The 6157 lies with its root at the east end, turned 180°, so its left branch points south toward row d and its right branch north toward row b.

The plan's labels with hidden digits ("61□□", "610□") are read as **6138** for every such curve and **6103** for every such straight. With those values every row fits the 20 cm grid. Row a ends about 10 mm short of the grid because the plan has no 6107; that is harmless for a dead-end siding.

## Decisions

### Spring switches (all switches)

Every switch behaves like a real **spring switch** (Rückfallweiche), which is also what Fleischmann's sprung blades model:

- **Trailing entry:** a train entering through a branch passes through to the root whatever the state. The switch keeps its state, and the drive box doesn't move.
- **Facing entry:** unchanged; the bogie follows the state.
- **Only the player throws**, by clicking a drive box. As today, a click does nothing while either bogie of the locomotive is on that switch.

This replaces the lasting trailing throw of the curved-switches effort. Every branch already routes to the root in every state, so trailing entries simply stop throwing anything. The code that throws on entry, and the rule that the rear bogie must not throw anything twice, go away. Their unit tests are rewritten to expect no throw.

### New piece types

Joint A is always index 0 at the origin with outward angle 180°. Lengths are in mm, angles in degrees, and the local frame has y up. Left-hand types turn CCW like the rest of the catalog, and right-hand types are their mirror images (y and all angles negated).

| Type | Kind | Joints and paths |
|---|---|---|
| 6114 | straight | 100 mm, like 6103. Its own id, drawn as a plain straight (no uncoupler mark). |
| 6138 | curve | R 647, 18°. Ends at (199.934, 31.666, 18°). |
| 6170 | standard point, left | A→B: line 200. A→C: arc R 647, 18° (exactly a 6138). States: 0 = B, 1 = C. |
| 6171 | standard point, right | Mirror of 6170. |
| 6157 | three-way point | A→B: line 200. A→C: arc R 647, 18° turning left. A→D: the same arc turning right. States: 0 = B (straight), 1 = C (left), 2 = D (right). |
| 6164 | double slip, left | See below. |
| 6116 | buffer stop | See below. |

#### 6164 double slip

- **Joints:** A (0, 0, 180°) and B (200, 0, 0°) end the straight. C is the diagonal's south-west end, at (100 − 105 cos 18°, −105 sin 18°) = (0.139, −32.447), with outward angle 198°. D is its north-east end, at (199.861, 32.447), with outward angle 18°.
- **Crossing paths:** A→B is a 200 mm line. C→D is a 210 mm line through the centre (100, 0).
- **Slip paths:** A→D is an arc tangent to +x at A, of radius ≈ 631, sweeping 18°, followed by a straight of 5.0 mm along 18° to D (corrected after implementation; estimated as 5.2). Solve R and L exactly from the arc+line closing on D. C→B is the point reflection of A→D about the centre (100, 0): a straight of 5.0 mm, then the arc ending tangent to +x at B.
- **States:**
  - 0 = crossing: A↔B, C↔D.
  - 1 = branch-off: A↔D, C↔B.
- **No root.** Every entry has a route in both states. Since switches no longer throw on entry, this needs no special case.
- **Drawing:** the two crossing paths overlap at the centre; draw all four paths in full.

#### 6116 buffer stop

- **Shape:** one joint (A, at the origin, outward 180°) and **no path**. It is a dead end: a bogie can't enter it, and a locomotive reaching it stops, as at any dead end today. There is no reverse yet, so the locomotive stays there.
- **Look:** 50 mm of ballast, sleepers and rails, then a bumper beam about 6 mm deep across the track. The locomotive body overhangs its front bogie by 45 mm (`kBodyLength` 190, bogies 100 apart), so a locomotive stopped at the joint never covers the beam.
- **Drawing support:** the track drawing must handle a piece with no path. The stub is drawn from the piece type's look, not from a path.

### Drive boxes

- **Shape:** each box keeps the curved switches' look: 50 × 14 mm, with a black knob and the click slack.
- **6170/6171:** one box, beside the root half on the side **away from the branch** (like the real 6172/6173). Start at the curved switches' placement: centre 60 mm along from A and about 37 mm from the straight's centreline. Adjust if it touches either route's ballast. Knob toward the track in state B, away from it in state C.
- **6157:** **two boxes**, one on each side near the root, mirror images of each other.
  - The left box (C side) shows and selects the left route; the right box (D side) the right route.
  - Clicking a side's box throws to that side's state, or back to 0 (straight) if that state is already set. Clicking the left box in state 2 goes straight to state 1. "Both thrown" can't exist.
  - Each knob is away from the track when its side's state is set, toward it otherwise.
- **6164:** one box at the middle (x = 100), on the side of D (+y), 40 mm from the centreline (corrected after implementation; 37 overlapped the slip path's ballast). Each click flips crossing ↔ branch-off; the knob is toward the track in crossing, away in branch-off.
- **Click semantics move into the piece type:** a piece type can have **several drive boxes**, and each box says what a click on it does to the state. Today's single optional box and its B↔C flip become the 2-state case.
- **`"flipDriveBox": true`** on a placed piece (optional, default false) mirrors its drive box(es) to the other side of the track. Use it where two boxes would collide. In the default GameMap, row c's 6170 needs it: unflipped, its box lands on the same spot as row d's 6171 box. An unknown or non-boolean value is a load error.

### Dump

- Every switch prints one `switch_<id>=<state>` line, as now.
- 6170/6171 print `B|C`, 6157 prints `B|C|D`, and 6164 prints `crossing|branch`.

### Default GameMap

- **Everything in the plan:** both loops and crossovers as today, plus rows a–e as above.
- **The outer-loop gap is split.**
  - The outer loop's 13.106 mm gap becomes two gaps of **6.553 mm**: one between `outer-last` (the left end's last 6125) and the row d start, and one between the end of row d and the right end's first 6125. Both are listed in `connections` like today's gap.
  - Row d gets its own `"at"`: x = 475.000 in today's frame, which lines it up with row c (row c starts at 474.9996). So the 6164 sits next to the 6157.
- **Known jumps.** Rows c and d are 72.52 mm apart, not 63.5 (this comes from the outer switches' C geometry), so not every joint can meet. These connections are made anyway, and each leaves a visible jump:

  | Connection | Jump (computed) |
  |---|---|
  | 6157 C ↔ 6164 D | ≈ (0.21, 8.41) mm |
  | row e 6170 C ↔ 6164 C | ≈ (0.337, 0.780) mm, 0.850 (corrected after implementation) |
  | row b 6138 ↔ 6157 D | ≈ 0.264 mm (corrected after implementation) |
  | the two outer-loop gaps | 6.553 mm each, along the row |

  The checker (`testing-log/070-default-two-loops-map-check.cpp` or its successor) must report exactly these, and every other connection must close within 1e-6 mm. The testing log records the list.
- **Placement and size:** the whole layout moves up so that row e (today at y ≈ −8.3) and every drive box fit. `size` is recomputed with an equal green margin on all sides.
- **Starting states:** every new switch starts at state 0 (straight, or crossing for the 6164). The outer switches start at **C**, including `sw-left-outer`, which used to start at B to show the trailing throw. The inner switches start at B.
- **The locomotive** runs clockwise on the outer loop at 300 mm/s as before, and stays on it: on row d, going west, it enters the 6164 at B in crossing and the 6171 trailing from B.
- **Switch ids:** readable ids, used in the dump: `sw-c-west` (row c 6170), `sw-d-west` (row d 6171), `sw-diag` (the diagonal 6171), `sw-e` (row e 6170), `three-way` (6157) and `slip` (6164), plus the four existing `sw-*-outer` / `sw-*-inner`.
- `gamemaps/test/outer-loop.json` stays as it is.

## Tickets

1. [Spring switches](issues/01-spring-switches.md)
2. [Standard points 6170/6171, curve 6138, straight 6114](issues/02-standard-points-and-plain-pieces.md)
3. [Buffer stop 6116](issues/03-buffer-stop.md)
4. [Three-way point 6157](issues/04-three-way-point.md)
5. [Double slip 6164](issues/05-double-slip.md)
6. [The whole of Gleisplan.jpg as the default GameMap](issues/06-full-plan-default-gamemap.md)
