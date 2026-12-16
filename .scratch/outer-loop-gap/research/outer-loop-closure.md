# Why the default GameMap's outer loop does not close

Researched 2026-12-16. Question: is the outer loop's gap in `gamemaps/default.json` a bug, or what the true piece geometry gives? Terms follow `GLOSSARY.md`. This builds on the earlier [Profi geometry research](../../train-game-mvp/research/profi-track-geometry.md) and the [curved-switches spec](../../curved-switches/spec.md). Fixing the gap is out of scope there ("fixing the outer loop's closure gap" is listed for later), so this is a new folder.

**Confidence key:** **[P]** primary (Fleischmann's own catalogue or manual); **[S]** secondary (planning software, dealers); **[F]** forum measurement or inference; **[C]** computed here.

## Verdict

**The gap is expected, given the best geometry available. It is not a wrong number or a wrong piece.**

- Every straight and plain curve the outer loop uses matches Fleischmann's own catalogue exactly.
- The default layout uses the same piece sequence as `Gleisplan.jpg` on both ends. The plan's bottom-row switches and uncoupler pieces are replaced by 6101s of the same total length, 2000 mm.
- The whole 13.106 mm gap comes from one modelling choice: the outer (C) branch of the curved switches 6174/6175. The app models it as a 63.5 mm straight followed by an R1 36° arc (`core/src/catalog.cpp:63-64`, built at `:35-47`). That shape comes from a forum CAD reading, not from Fleischmann.
- Fleischmann's catalogue draws the plan's exact end configuration with the outer track at 63.5 mm. That drawing would need the C joint about 11 mm away from where the app puts it.
- The same catalogue page has a second drawing, and it fits the app's model exactly. No rigid piece can satisfy both drawings, so the catalogue drawings are idealised ("geschönt"). On real track the ~13 mm is absorbed by joint play: about 0.4 mm over each of the outer loop's 32 joints.
- So the gap can't be resolved from primary sources. What remains open is the real 6174/6175 outer-branch geometry. It is not a layout bug.

## 1. Sources read

- **The Fleischmann catalogue.** The geometry figures come from **Fleischmann's own English catalogue, pages 181–192**, "The Profi-Track system". It is a **primary source [P]**. Pages 190–192 cover turntables and contain no track geometry.
- **`Gleisplan.jpg`**: a Fleischmann layout plan, 288 × 95 cm.
- **Fleischmann *HO-Profi-Gleis Weichen* manual, p. 3** ([manualslib](https://www.manualslib.de/manual/67653/Fleischmann-Ho-Profi-Gleis-Weichen.html?page=3)) [P]. Its geometry section does not mention 6174–6177.
- **fleischmann.de 6174 page** ([link](https://www.fleischmann.de/fen/6174-curved-turnout-left.html)) returns HTTP 403 to fetches. A search excerpt only repeats the R1→R2 and "inner curve = 6120" wording.
- **[de.rec.modelle.bahn thread on curved-switch geometry](https://de.rec.modelle.bahn.narkive.com/ejaHpJHX/geometrie-fleischmann-profi-bogenweiche)** [F].
- **[trackplanner.io Profi catalogue](https://trackplanner.io/en/track-systems/fleischmann-profi)** [S].

### Every dimension stated in the catalogue (pp. 181–192)

| Item | Value | Catalogue page |
|---|---|---|
| Gauge; ballast bed width; rail height | 16.5 mm; 32–33 mm; 2.5 mm (bed height 5.5) | 182, cross-section |
| 6101 "basis" track | 200 mm; 5 make 1 m; "20 cm grid" | 182, 184 |
| 6102 / 6103 / 6107 | 105 / 100 / 10 mm | 183 table, 184 |
| 6106, 6109 flexible | 800 mm | 183, 184 |
| 6110 adjustable | 80–120 mm | 183, 184 |
| 6111 / 6114 uncoupler | 100 mm each ("corresponds to 6103") | 182, 183, 184 |
| 6116 buffer stop | in table, **no length given**. Drawn about 100 mm on the p. 183 grid. | 183, 184 |
| 6120 / 6122 | R1 = 356.5 mm (outer Ø 746), 36° / 18°; 10 / 20 to a circle | 183, 185 |
| 6125 / 6127 | R2 = 420.0 mm (Ø 873), 36° / 18° | 183, 185 |
| 6131 / 6133 | R3 = 483.5 (Ø 1000), R4 = 547 (Ø 1127), 18° | 183, 185 |
| 6138 counter-curve | R = 647 mm (Ø 1327), 18° | 183, 185 |
| 6139 | R = 788 mm, 7.5° | 183, 185 |
| Radius spacing | "distance between track radii remains constant at 63.5 mm" | 182, 185 |
| Parallel track spacing | 63.5 mm, centre to centre, via standard points; 95 mm via the 36° crossing 6160 | 182, 183 (left scale), 189 |
| 6170–6173 standard point | straight 200 mm; branch = 6138 (R647, 18°); frog angle 12°; 6138 after the branch gives 63.5 again | 182, 183, 186 |
| 6157/6158 three-way | 200 mm; both branches = 6138 | 183, 188 |
| 6164–6167 double slip | straight 200 mm, crossing route 210 mm, 18° | 182, 183, 189 |
| 6160 crossing | 105 mm, 36° | 183, 189 |
| 6162/6163 crossing | 200 mm (crossing track 210), 18° | 183, 189 |
| 6178–6181 express point | straight 300 mm; 9.5° frog; opposite curve 6138 | 183, 188 |
| **6174–6177 curved point** | table: "Curved point … **200 mm**" (no radius, no angle). Text: "change from one track circle with radius 1 into another circle of radius 2"; "**The inner curve of the curved points corresponds to curved track 6120**"; "the crossing from inner to outer tracks begins with a curved point in the inner track at the start of the quarter arc" | 183, 187 |
| 6152 C / 6154 C turntables | bridge 310 / 183 mm; 7.5° / 15° exits | 191, 192 |

**What the figures on p. 187 imply** (boxed panel, bottom right):
- **Upper figure.** One R1 track splits at a 6174 into two R1 rings: 6120, 6122, 6122, 6120 on both. They rejoin at a 6175, with "63,5" marked between the rings at the bottom. This holds exactly for *any* outer branch of the form "straight `s` + R1 36°", with bottom spacing = `s`. The label gives `s` = 63.5, which is the app's model [C].
- **Lower figure.** Two parallel tracks turn 180°. The outer track is **6122, 6174, 6125** and the inner is **6122, 6120, 6175**, mirrored on the right half, with "63,5" between them at the bottom. This is **exactly the lower quarter of each end of `Gleisplan.jpg`**. Spacing 63.5 here means the outer track ends on the R2 circle concentric with the inner R1, like a pure-R2 quarter.

## 2. Piece table: app vs verified

App values are from `core/src/catalog.cpp:60-64`: `straight()` at `:12-19`, `curve()` at `:21-30`, `curvedSwitch()` at `:35-47`.

| Piece | Used in default layout | App value | Verified value | Source | Match |
|---|---|---|---|---|---|
| 6101 | both rows of both loops | straight 200 | 200 mm | [P] cat. p. 182–184; manual p. 3 | yes |
| 6120 | inner ends | R 356.5, 36° | R1 356.5, 36° | [P] cat. p. 183, 185 | yes |
| 6122 | both ends | R 356.5, 18° | R1 356.5, 18° | [P] cat. p. 183, 185 | yes |
| 6125 | outer ends | R 420, 36° | R2 420.0, 36° | [P] cat. p. 183, 185 | yes |
| 6127 | outer ends | R 420, 18° | R2 420.0, 18° | [P] cat. p. 183, 185 | yes |
| 6174/6175 A→B (inner) | crossovers, inner loop | R 356.5, 36° (= 6120), B (209.545, ±68.085, ±36°) | "inner curve corresponds to 6120" | [P] cat. p. 187 | yes |
| 6174/6175 A→C (outer) | **outer loop** | line 63.5, then R 356.5 36°; C (273.045, ±68.085, ±36°) | **Not published by Fleischmann.** Forum CAD: "a bit over 60 mm" straight + R1 36° (Neumann); 63.5 + R1 (Feddern) | [F] narkive thread. Catalogue p. 187 drawings conflict (§4). | **unverified** |
| 6174–6177 "length" | n/a | not modelled | catalogue table says 200 mm. Matches no path: A→B arc 224.0, chord 220.4; A→C chord 281.4 | [P] cat. p. 183 | unexplained |
| 6102 / 6103 | not in default | 105 / 100 | 105 / 100 | [P] cat. p. 183 | yes |

Pieces in the plan that the app does not model (the bottom rows use 6101s of the same total length instead):

| Piece | Verified | Source |
|---|---|---|
| 6170/6171 | straight route 200 mm; branch R647 18° (= 6138); frog 12° | [P] cat. p. 182, 186; manual p. 3 |
| 6157 | 200 mm; branches = 6138 | [P] cat. p. 183, 188 |
| 6164 | straight 200, crossing 210, 18° | [P] cat. p. 183, 189 |
| 6114 | 100 mm | [P] cat. p. 182–184 |
| 6116 | about 100 mm, from the drawing only | [P] drawing, cat. p. 183; [S] trackplanner |
| "610□" / "61□□" labels in the plan | probably 6103 and 6138. Not needed for the outer loop. | [F], see earlier research |

## 3. Does the default layout follow the plan?

Reading `Gleisplan.jpg`:
- **Outer loop:** top row 10 × 6101. Right end, top to bottom: 6125, 6125, 6127, 6122, 6175, 6125. Left end, top to bottom: 6125, 6125, 6127, 6122, 6174, 6125. Bottom row, left to right: 6171, 6114, 6 × 6101, 6114, 6164, 6101. That is 200 + 100 + 1200 + 100 + 200 + 200 = **2000 mm**.
- **Inner loop:** ends 6120, 6120, 6122, 6122, 6120, then the curved switch (174 on the right, 175 on the left). Bottom row: 6170, 6114, 7 × 6101, 6114, 6157, which is also 2000 mm.

Built in `gamemaps/default.json`:
- **Outer loop:** bottom row 10 × 6101 (`:11-20`). Right end, bottom to top: 6125, 6175 entered at C, 6122, 6127, 6125, 6125 (`:23-28`). Top row 10 × 6101. Left end: 6125, 6125, 6127, 6122, 6174 leaving at C, 6125 (`:43-48`). The closing connection is `outer-last` B ↔ `start` A (`:91`).
- **Inner loop:** follows the plan's end sequence (`:51-76`).

The pieces, their order and their orientation all match the plan: the outer loop rides the switches' C branch and the inner loop their B branch, with the crossovers on B ↔ C. Row lengths are equal (2000 mm), so swapping the plan's bottom-row pieces cannot cause a gap. **The layout is not responsible.**

## 4. Closure arithmetic

Method: chain the arcs and lines in mm, with y up and CCW positive, starting at `start` A heading east. The run goes along the bottom row, then the right end (switch path C→A: arc, then straight), the top row, and the left end (switch A→C: straight, then arc). Each end turns 180°, so the heading always closes. The only possible error is in position. The left end is the *mirror* of the right end, not a 180° rotation of it, so their x overshoots add up instead of cancelling [C].

| Outer-branch model for 6174/6175 | Loop gap | Outer centreline height | Bottom spacing to inner loop |
|---|---|---|---|
| **App: 63.5 straight + R1 36°** (Feddern) | **13.106 mm in x**, 0° | 849.02 | 72.52 |
| 60 straight + R1 36° (Neumann) | 15.27 mm | 845.69 | 69.19 |
| 0 straight (C = 6120) | 52.35 mm | 788.63 | 12.13 |
| C replaced by a 6125 (R2 36°) | 6.22 mm | 820.38 | 43.88 |
| Pure R2 ends (5 × 36° R2) | 0 | 840.00 | 63.5 |

- **Measured in the app.** The repo's checker (`testing-log/070-default-two-loops-map-check.cpp`), compiled in the scratchpad against `build/headless/libtrain_core.a` and run on the current `gamemaps/default.json`, gives "gap 13.106 mm, -0.000 deg: 0 start A <-> 31 outer-last B at (481.55, 55.00)". All 66 other connections close within 5.4e-13 mm, and the outer centreline is 849.02 mm high. This agrees with `testing-log/070-default-two-loops-map.md` and the computation above.
- **The forum agrees.** Feddern's numbers for this two-track catalogue example are "72,52 mm Gleisabstand und 6,55 mm fehlendes Gleis im Außenbogen". That is 6.553 mm per end, ×2 = 13.106 mm, reproduced exactly [F]+[C].
- **What the catalogue's lower drawing on p. 187 requires.** For the plan to close *and* keep the drawn 63.5 spacing, the outer quarter must end where a pure-R2 quarter ends. Solving for the switch's C joint (local frame, A at the origin heading +x) gives **C = (266.49, 77.11, 36°)**. The app has (273.05, 68.09), so the required C lies (−6.55, +9.02) away, |11.15| mm. As "straight + arc", it would be a 29.2 mm straight plus an R ≈ 403.7 arc. In that model C − B = (56.95, 9.02), |57.66| [C].
- **What the upper drawing on p. 187 requires.** C − B = (63.5, 0), |63.5|. The app's model satisfies this exactly [C].
- **The two drawings conflict.** The inner branch is fixed as 6120 [P], so both drawings cannot hold for one rigid piece. At least one catalogue drawing is idealised. Contributors in the forum thread say the same: catalogue examples are "geschönt", and Fleischmann reportedly confirmed this at the 2003 IMA [F].

## 5. Conclusion

- **Not a catalogue bug.** All plain pieces match the official catalogue.
- **Not a layout bug.** The sequence, the orientation and the row lengths match the plan.
- **Source of the gap.** The plan's ends switch from R2 onto R1 (6122) and back out through a curved switch's outer branch. The only shape for that branch with a quantitative source (63.5 + R1, forum CAD, and the only one consistent with the p. 187 upper drawing) leaves 6.55 mm at each end. The catalogue's own drawing of this exact configuration silently assumes a different branch shape.
- **On real track.** The plan works because 13 mm is about 0.4 mm per joint over 32 joints. That is within Profi joint play. Neumann also noted the real outer branch may hide a transition curve.

If the app should close exactly, the possible changes (a decision for a later ticket, not made here) are:
- (a) Use joint tolerance in the layout.
- (b) Change the 6174/6175 C geometry to (266.49, 77.11). This makes this plan close with 63.5 spacing, but breaks the exact crossover closure: the crossover needs |C − B| = 63.5 along the root tangent.
- (c) Use a 6110-style compensator.
- (d) Use pure-R2 outer ends, which drops the switches from the outer loop.

### Decision (2026-12-16): custom filler pieces

Not fixing it now. When we do, we will **introduce custom pieces to fill such gaps**. We will not change the 6174/6175 geometry, which would move the error to the crossovers (§4), and we will not rely on joint tolerance.

- **Custom pieces are created in the editor.** An editor can create a custom piece type and add a piece of that type to the layout. The real Fleischmann catalogue stays as it is.
- **This layout gets straight fillers, not curves.** The mismatch is purely along the rows: 13.106 mm, with 0 mm across them and a 0° heading error. The chain ends 13.106 mm short of `start` A while already heading east, so the track is *missing*, not overlapping. A straight supplies exactly that. A curve would add a turn and a sideways offset that something else would have to cancel.
- **Where the fillers go.** They go in the outer loop's bottom (eastbound) row, between the two outer switches: one **6.553 mm** straight at each end of the row, between the row and each end's first 6125 (`gamemaps/default.json:11` / `:23`, and `:48`). For one rigid layout, a single 13.106 mm piece anywhere in that row works equally well.
  - Adding the 13.106 mm to the bottom row closes the loop: the gap goes from 13.106 to under 0.001 mm [C].
  - Taking the same length out of the *top* row would also close it [C], but that would need a shortened standard piece, not an added filler.
- **Why the crossovers are unaffected.** Every other cycle of the map closes today (§4, the checker). The only open joint, `start` A ↔ `outer-last` B, lies on the bottom segment between `sw-left-outer` C and `sw-right-outer` C. Lengthening that segment closes the one cycle that runs through it and leaves the crossover and inner-loop cycles alone. This is by computation only. It can't be checked in the app until custom piece types exist.

## Open questions / unverified

1. **The true outer-branch geometry of 6174–6177.** Neither Fleischmann's catalogue, the switch manual nor the (blocked) product page states it. Only forum CAD supports it [F]. A physical measurement or a CAD library (AnyRail, SCARM, WinTrack) would help, but those are secondary too. The trackplanner.io changelog notes it once drew the branch at R366.5, 6.2 mm off, and now ends it "where an R1 curve (356.5 mm, 36°) ends". That only concerns the branch without a lead-in straight (the inner one, B).
2. **The meaning of "200 mm" for 6174–6177** in the catalogue table (p. 183). It fits no path or chord.
3. **6116 length.** No figure in the catalogue; about 100 mm from the drawing.
4. **6157 branch radius.** "Corresponds to 6138" [P], so R647. 6164 slip-curve shape: trackplanner gives R631 [S].
5. **Whether the real plan relies on joint play or on a slightly different real piece.** The forum suggests play [F]. No primary source.
