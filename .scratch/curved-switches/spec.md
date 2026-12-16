# Curved switches 6174 / 6175

Settled in a grilling session on 2026-12-16. Terms follow `GLOSSARY.md`; hard-to-reverse decisions are in `docs/adr/`. The build tickets are in `issues/`, numbered in dependency order. Work the frontier: any ticket whose blockers are all done.

## Goal

At the end of this effort, the default GameMap has the outer and the inner loop of `Gleisplan.jpg`, joined at each end by a crossover made of a 6174 and a 6175 curved switch. The player throws a switch by clicking its drive box. A train entering a switch from a branch throws the switch itself.

## Scope

- In scope: piece types **6174** and **6175** only, with their behaviour, their look and the default GameMap.
- Out of scope, for later efforts: every other switch (6170/6171, 6157, 6164/6165), the station tracks on the inner bottom row, buffer stops, wagons, fixing the outer loop's closure gap, a layout editor, and any route indicator other than the drive box.

## Decisions

### Paths become segment sequences

A path is a **sequence of segments**, each a line or an arc, joined end to end. Today a path is a single line or a single arc. Length, `pointAt(t)` (proportional to distance along the whole sequence) and `reversed()` (segments reversed and in reverse order) work over the sequence. Track drawing draws every segment. Existing pieces become one-segment paths.

### Piece types 6174 and 6175

Joint **A** (index 0) is the root, at the origin with outward angle 180°. Joint **B** (index 1) is the inner branch. Joint **C** (index 2) is the outer branch. 6174 turns left (CCW) like the rest of the catalog, and 6175 is its mirror image (y and all angles negated), turning right. In the piece's local frame (mm, y up), 6174 has these paths:

| Path | Segments | End joint (x, y, outward angle) |
|---|---|---|
| A→B | arc R1 = 356.5, centre (0, 356.5), start −90°, sweep +36° (exactly a 6120) | B (209.545, 68.085, 36°) |
| A→C | line (0,0)→(63.5,0), then arc R1 = 356.5, centre (63.5, 356.5), start −90°, sweep +36° | C (273.045, 68.085, 36°) |

Both paths are also stored in reverse, as the catalog already does.

The outer branch's shape comes from the forum CAD model in [the geometry research](../train-game-mvp/research/profi-track-geometry.md) (Feddern, s = 63.5). It was chosen because with it the plan's crossover closes **exactly**: 0.00 mm and 0°. Every other candidate left a gap of 3.5 to 73 mm, and a plain 6125 outer branch would put the outer loop's bottom row only 43.9 mm from the inner one. (The computation is reproducible: arcs and lines chained along the plan's right end.)

**States** (route = exit joint per entry joint A, B, C):

| State | Name | A → | B → | C → |
|---|---|---|---|---|
| 0 | B | B | A | A |
| 1 | C | C | A | A |

### Throwing

- **Facing entry** (a bogie enters through A): the bogie follows the current state. Nothing changes.
- **Trailing entry** (a bogie enters through B or C): the switch is **thrown** to the state whose route from A leads to that joint, if it isn't already set that way. The throw is lasting, and the drive box shows it. This applies to either bogie in either direction of travel. Positions that are only computed (the rear bogie found by walking back from the front one) must not throw anything a second time or the wrong way. Movement therefore changes switch states, so the layout's states become mutable during a step. (Paths are keyed by (entry, exit), so a bogie already on a switch keeps its path, as ADR 0002 already says.)
- **The player throws** a switch by left-clicking its drive box: the state flips (B ↔ C). The click does nothing if **either bogie** of the locomotive is on that switch. Bogies are 100 mm apart and the shortest switch path is about 224 mm, so a locomotive can never straddle a switch with no bogie on it. Wagons will need this revisited.
- How the piece type expresses "entering here throws to state X" (data on the piece type, or worked out from the routes) is up to the implementer.

### The drive box

It looks like the drive of the electrically operated versions, 6176/6177, as shown in an official Fleischmann reference for the Profi track system.

- It's a grey box of about 50 × 14 mm, with its long side parallel to the track. It sits on the **convex side** of the curve (6174: right of A→B, local −y; 6175: mirrored), beside the root half of the switch, between the root and where the branches part, and clear of the ballast. Starting point: centre about 60 mm along from A, about 36 mm from the centreline. It's fixed per piece type, so the map file has no field for it.
- A small black knob on the box sits **toward the track** in state B and **away from it** in state C. The knob is the only thing that shows the state: no route highlighting and no hover effect.
- The click target is the box plus a few mm of slack on every side.
- Both routes are drawn in full (ballast, sleepers, rails) in the existing "Model" style. The box and knob are drawn over the track and under the locomotive.

### Map file and loading

- The existing per-piece `"state"` int sets the initial state, with a default of 0. For 6174/6175, 0 = B and 1 = C.
- A `"state"` outside the piece type's states (for example 2 on a switch, or 1 on a plain piece) is a **load error**, shown in the existing error popup.

### Default GameMap

- The two loops of `Gleisplan.jpg`:
  - **Outer loop** as in the plan. Each end is 6125, 6125, 6127, 6122, the outer-loop switch (its C branch on the loop) and 6125. Top and bottom rows are 10 × 6101.
  - **Inner loop**. Each end is 6120, 6120, 6122, 6122, 6120 and the inner-loop switch (its B branch on the loop). Top and bottom rows are 10 × 6101; the plan's station pieces become plain straights.
  - **Crossovers**: on the right, the outer 6175's B joint is connected to the inner 6174's C joint. On the left it's the mirror image: an outer 6174 and an inner 6175.
- The crossovers close exactly and the inner loop closes exactly. The outer loop misses closing by about 13.1 mm. That gap stays as **one visible jump** at its closing connection, deliberately, so it can be fixed later.
- The switches have readable ids, used in the dump: `sw-right-outer`, `sw-right-inner`, `sw-left-outer`, `sw-left-inner`.
- The locomotive runs **clockwise on screen** (along the top row to the right, then down the right end) on the outer loop at 300 mm/s:
  - On the right end it makes a facing entry into `sw-right-outer`, which starts at C, so the locomotive stays on the outer loop.
  - On the left end it makes a trailing entry into `sw-left-outer` from C. That switch **starts at B**, so the first lap shows the automatic throw. (This refines "outer switches start at C" from the grilling session: a trailing entry from C into a switch already at C would show nothing.)
  - The inner switches start at B.
- The `size` is recomputed so the drive boxes and the ballast stay clear of the map edge, with an equal green margin on all sides.
- `gamemaps/test/outer-loop.json` stays as it is.

### Testing hooks

- New script command `click <x> <y>`: a left click at window point (x, y).
- The dump gains one `switch_<id>=B|C` line per switch: the piece id, or the piece index for a piece without an id.

## Tickets

1. [Paths as segment sequences](issues/01-paths-as-segment-sequences.md)
2. [Curved switch piece types on the track](issues/02-curved-switch-piece-types.md)
3. [Trailing entry throws the switch](issues/03-trailing-entry-throws-the-switch.md)
4. [Drive box: drawn and clicked](issues/04-drive-box.md)
5. [Two loops with crossovers as the default GameMap](issues/05-two-loops-default-gamemap.md)
