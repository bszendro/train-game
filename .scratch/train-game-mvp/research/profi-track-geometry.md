# Fleischmann Profi H0 track geometry (research for ticket 03)

Researched 2026-12-08. Answers [issue 03](../issues/03-profi-track-geometry.md). World units are millimetres; terms follow `GLOSSARY.md` (piece type, placed piece, layout, locomotive, wagon).

**Confidence key:** **[P]** = primary source (Fleischmann/Modelleisenbahn GmbH manual or product page text); **[S]** = consistent secondary sources (catalogue databases, dealers); **[F]** = forum measurement or inference; **UNCONFIRMED** = could not be verified, treat as an assumption.

Profi track is discontinued. Fleischmann's own product pages (fleischmann.de) returned HTTP 403 to automated fetches, so their text was read only through search-engine excerpts. The Fleischmann "HO-Profi-Gleis Weichen" operating manual was read through manualslib.

## 1. System constants

| Quantity | Value | Source |
|---|---|---|
| Gauge (H0, NEM 010) | 16.5 mm, scale 1:87 | [S] [Wikipedia: Nenngröße H0](https://de.wikipedia.org/wiki/Nenngr%C3%B6%C3%9Fe_H0) |
| Parallel track spacing (centre to centre) | **63.5 mm** | [P] Profi switch manual: "Der Parallelgleisabstand beträgt 63,5 mm" ([manualslib p.3](https://www.manualslib.de/manual/67653/Fleischmann-Ho-Profi-Gleis-Weichen.html?page=3)) |
| R1 | 356.5 mm | [S] [trackplanner.io](https://trackplanner.io/en/track-systems/fleischmann-profi), many dealer listings |
| R2 | 420.0 mm (= R1 + 63.5) | [S] same |
| R3, R4 (not in plan) | 483.5, 547 mm | [S] trackplanner.io |
| Standard switch angle | 18° | [P]/[S] fleischmann.de 6170 page (search excerpt), trackplanner.io |
| Bedding/sleeper width (for rendering) | not found | UNCONFIRMED |

Curves follow a 36° system (10 × 36° = full circle). Half pieces are 18°. The 63.5 mm spacing is exactly R2 − R1, so concentric R1/R2 curves stay at the parallel spacing.

## 2. Piece types

Each piece's origin is endpoint A at (0,0), heading +x (0°). Positive y is to the **left** for left-hand pieces; mirror y for right-hand pieces. Endpoint headings point *out of* the piece. For an arc of radius R through angle a, the far end is at (R·sin a, R·(1−cos a)) with heading a.

### Plain pieces (MVP)

| Piece type | Kind | Geometry | Far endpoint B (x, y, heading) | Arc length | Source |
|---|---|---|---|---|---|
| 6101 | straight | 200 mm | (200, 0, 0°) | 200 | [P] manual ("200 mm (=Gleis 6101)") |
| 6102 | straight | 105 mm | (105, 0, 0°) | 105 | [P] manual: DKW diagonal 210 mm = two 6102; [S] hpw, trackplanner |
| 6103 | straight | 100 mm | (100, 0, 0°) | 100 | [P] manual: fast switch 300 mm = 6101 + 6103; [S] |
| 6107 | straight | 10 mm | (10, 0, 0°) | 10 | [S] |
| 6110 | adjustable straight | 80–120 mm | (L, 0, 0°) | L | [S] |
| 6106 | flex track | 800 mm | n/a | — | [S] (not a fixed piece type) |
| 6114 | straight (mech. uncoupler) | 100 mm | (100, 0, 0°) | 100 | [S] hpw-modellbahn, trackplanner |
| 6116 | buffer-stop track | 100 mm, **one endpoint only** | — | 100 | [S] trackplanner only; length **UNCONFIRMED** (hpw gives none). Plan box width (~50 px ≈ 100 mm) agrees |
| 6120 | curve R1 | 356.5 mm, 36° | (209.545, 68.085, 36°) | 223.996 | [S]; inner arc 224.06 mm quoted by a dealer for 6174 |
| 6122 | curve R1 | 356.5 mm, 18° | (110.164, 17.452, 18°) | 111.998 | [S] |
| 6125 | curve R2 | 420 mm, 36° | (246.870, 80.215, 36°) | 263.894 | [S] |
| 6127 | curve R2 | 420 mm, 18° | (129.787, 20.560, 18°) | 131.947 | [S] |
| 6138 | curve (switch counter-curve) | 647 mm, 18° | (199.934, 31.666, 18°) | 203.261 | [S] trackplanner, hpw; [P] manual says the branch of the standard switch "entspricht Gleis 6138" |

**Illegible "610□" / "61□□" labels in the plan.** These are inferences [F]:
- The short straight boxes labelled "610□" (bottom row next to 6114/6170, and next to 6157) are about 45–50 px wide. At the plan's scale of about 2.0 mm/px (2880 mm / ~1430 px) that is about 100 mm, so they are **6102 (105) or 6103 (100)**, most likely 6103. **UNCONFIRMED.**
- The angled "61□□" boxes directly after a switch's diverging branch (left of the bottom row after 6171, upper siding after 6171, and the pieces leading to the 6116 siding and into the 6157) are about 190–200 mm long and sit where the manual says a 6138 brings a diverging track back to parallel. So they are **most likely 6138**. **UNCONFIRMED.**
- 6106 (flex) and 6110 (adjustable) are not fixed pieces and do not fit the label widths. 6107 is far too short.

### Switch pieces (layout format must express these; behaviour out of scope)

| Piece type | Kind | Endpoints (x, y, heading) | Source / confidence |
|---|---|---|---|
| 6170 / 6171 | standard switch L / R | A root (0,0,180°); B through (200, 0, 0°); C diverge = 6138 arc R647 18°: (199.934, ±31.666, ±18°) | [P] 200 mm straight; [S] 18°, R647, frog angle 12° (fleischmann.de 6170 excerpt, h0.eu). Two diverging branches + 6138 counter-curves give 2 × 31.666 = 63.33 mm, which Fleischmann calls 63.5 (0.17 mm nominal slack) |
| 6157 | **three-way switch** (not a slip or crossing) | A (0,0,180°); B (200,0,0°); C (199.934, +31.666, +18°); D (199.934, −31.666, −18°) | [P] straight 200 mm, branch = 6138 for "Normalweiche, Dreiwegweiche, DKW"; [S] 18° ([railwaymates](https://railwaymates.com/de/kits/fleischmann-6157-profi-track-three-way-point-manual--1057759), h0.eu). Branch radius assumed equal to 6170: **UNCONFIRMED** |
| 6164 / 6165 | double slip L / R | Two straight tracks crossing at their midpoints: 200 mm on the x axis, ends (±100, 0); diagonal 210 mm at 18°, ends ±(99.861, 32.447). Slip routes connect the adjacent ends | [P] straight 200 mm, diagonal 210 mm; [S] 18° (h0.eu 6164). Midpoint crossing and the exact slip curve geometry **UNCONFIRMED** |
| 6174 / 6175 | curved switch L / R, 36° | A root (0,0,180°); inner branch = R1 36° (6120): (209.545, ±68.085, ±36°); outer branch: **straight s + R1 36°**, so (s + 209.545, ±68.085, ±36°) with s ≈ 60–63.5 mm | Official text (fleischmann.de 6174, search excerpt): moves from the R1 circle to the R2 circle, "inner curve corresponds to 6120". [S] R1 36°, inner arc 224.06 ([2nd1st](https://www.2nd1st.eu/h0_fleischmann_6174_w_-_bogenweiche_links_36_)). Outer branch per forum scan/CAD: 60 mm straight at root then R1 36° (T. Neumann), or 63.5 mm (G. Feddern), [F] ([narkive thread](https://de.rec.modelle.bahn.narkive.com/ejaHpJHX/geometrie-fleischmann-profi-bogenweiche)). The thread says the catalogue plans "cannot be constructed uniquely". Outer-branch geometry **UNCONFIRMED** |
| 6178–6181 (not in plan) | fast switch | straight 300 mm | [P] |

## 3. Reading the plan (`Gleisplan.jpg`)

Outer loop, clockwise from the top-left end of the top row:
- **Top row:** 10 × 6101 = 2000 mm.
- **Right end (top to bottom):** 6125 (R2 36°), 6125 (R2 36°), 6127 (R2 18°), **6122 (R1 18°)**, **6175 (curved switch, root at the top; outer loop takes the outer branch)**, 6125 (R2 36°). Total angle: 36+36+18+18+36+36 = **180°** ✓.
- **Bottom outer row (right to left):** 6101, 6164 (straight route 200), 6114 (100), 6 × 6101, 6114 (100), 6171 (straight route 200). Total: 200 + 200 + 100 + 1200 + 100 + 200 = **2000 mm** ✓.
- **Left end:** the mirror image, 6125, 6174, 6122, 6127, 6125, 6125.

The 6122 (R1) in the outer column is deliberate: a curved switch's root sits on R1, per the official text.

## 4. Loop-closure arithmetic (outer loop)

Convention: y points down, heading θ is measured clockwise from east, and curves turn right. An arc of radius R from θ0 to θ1 gives Δx = R(sin θ1 − sin θ0) and Δy = R(cos θ0 − cos θ1). A straight of length L at θ gives Δx = L cos θ and Δy = L sin θ.

Right end, starting at the end of the top row (heading 0°):

| Piece | θ0 → θ1 | Δx | Δy |
|---|---|---|---|
| 6125 + 6125 + 6127 (R2) | 0 → 90 | 420 · (1 − 0) = +420.000 | 420 · (1 − 0) = +420.000 |
| 6122 (R1) | 90 → 108 | 356.5 · (0.95106 − 1) = −17.448 | 356.5 · (0 + 0.30902) = +110.165 |
| 6175 outer: straight s | 108 | s · cos108 = −0.30902 s | s · sin108 = +0.95106 s |
| 6175 outer: R1 arc | 108 → 144 | 356.5 · (0.58779 − 0.95106) = −129.506 | 356.5 · (−0.30902 + 0.80902) = +178.250 |
| 6125 (R2) | 144 → 180 | 420 · (0 − 0.58779) = −246.870 | 420 · (−0.80902 + 1) = +80.211 |
| **Sum** | 180 | **26.176 − 0.30902 s** | **788.627 + 0.95106 s** |

The left end mirrors the right end, so the y offsets cancel and headings total 360°. Both straight runs are 2000 mm. The loop therefore closes only if the right end's Δx is 0. **x-gap = 2 · Δx_end**:

| Outer-branch model for 6174/6175 | Δx per end | **Loop x-gap** | Bottom row y (centre) | Spacing to inner R1 row (776.5) |
|---|---|---|---|---|
| s = 63.5 + R1 36° (Feddern) | +6.553 | **13.1 mm** | 849.0 | 72.5 (nominal 63.5) |
| s = 60 + R1 36° (Neumann scan) | +7.635 | **15.3 mm** | 845.7 | 69.2 |
| Replace switch by 6125 (R2 36°) | +3.108 | 6.2 mm | 820.4 | 43.9 |
| Exact closure would need s = 84.7 | 0 | 0 | 869.2 | 92.7 |
| **Pure R2 end: 6125, 6125, 6127, 6127, 6125, 6125** | **0.000** | **0 (closes exactly)** | 840.0 | 63.5 ✓ |

The forum figures agree with this computation. Feddern reported "6.55 mm missing" and a 72.52 mm spacing for the two-track catalogue example, and these values reproduce both.

**Conclusion:** with the best available curved-switch geometry, the plan's outer loop **does not close exactly**. It overshoots by about 13 mm in x (about 6.5 mm at each end) and the bottom spacing is about 9 mm too wide. On real track, roughly 40 rail joints with ~0.3 mm play each absorb this. Fleischmann's catalogue plans are known to be "geschönt" (idealised), per the narkive thread.

**Recommendation for the MVP acceptance layout (outer loop without switches):** use each end as 6125, 6125, 6127, **6127**, **6125**, 6125, so the 6122 + 6175 become 6127 + 6125. Replace the bottom row's 6171/6164 straight routes with 6101s. This closes **exactly** (Δx = 0, heading 360°), keeps the top/bottom straights at 2000 mm, and stays on R2. For a layout that keeps the real curved switches, the closure check needs a tolerance of at least ~15 mm, or a deliberate compensator piece (like 6110). This is a decision for the layout/geometry ticket.

## 5. Footprint check (288 × 95 cm)

- **Width:** the centreline extends 2000 + 2 · R2 = **2840 mm**, plus half a track width on each side (bedding width UNCONFIRMED, roughly 40 mm), giving about 2880 mm ✓.
- **Height:** the outer loop's centreline spans 849 mm (switch model) or 840 mm (pure R2). The plan has one more siding row below the outer loop (6116 row, about +63.5 mm), giving a centreline span of about 905–912 mm. With half a track width on each side that is about 950 mm ✓.
- **Image scale check:** 2880 mm across about 1430 px gives about 2.0 mm/px. One 6101 box is about 98 px ≈ 197 mm, which fits [F].

## 6. H0 rolling-stock dimensions (1:87) for MVP defaults

| Prototype | Length over buffers | Bogie pivot spacing | Bogie/axle wheelbase | H0 (÷87) | Source |
|---|---|---|---|---|---|
| DB V 160 family BR 218 diesel (locomotive) | 16 400 mm | 8 600 mm | 2 800 mm | **188.5 / 98.9 / 32.2 mm** | [S] [Wikipedia BR 218](https://de.wikipedia.org/wiki/DB-Baureihe_218) |
| DB n-Wagen "Silberling" coach (bogie wagon) | 26 400 mm | 19 000 mm | 2 500 mm | **303.4 / 218.4 / 28.7 mm** (shortened 1:100 models: about 264 mm) | [S] [Wikipedia n-Wagen](https://de.wikipedia.org/wiki/N-Wagen) |
| G 10 covered 2-axle goods wagon | ~9 100 mm | — (2 axles) | ~4 000 mm (one source gives 4 500) | ~105 / — / ~46 mm | **UNCONFIRMED** |

**Suggested MVP defaults** (each vehicle sits on two track points, per map.md):
- Locomotive: 190 mm long, points 100 mm apart.
- Wagon: 2-axle, 105 mm long, points 46 mm apart; or a bogie coach, 264 mm long, points 190 mm apart (1:100 shortened style, gentler overhang on R1).
- Coupling gap: about 0 (buffer to buffer).

## Sources

- Fleischmann, *HO-Profi-Gleis Weichen* operating manual, pp. 2–4 (via manualslib): https://www.manualslib.de/manual/67653/Fleischmann-Ho-Profi-Gleis-Weichen.html?page=3
- fleischmann.de product pages 6170 / 6174 / 6164 (HTTP 403 to fetch; read through search excerpts): https://www.fleischmann.de/fen/6170-turnout-left-hand.html, https://www.fleischmann.de/fen/6174-curved-turnout-left.html
- h0.eu catalogue (6157 length 200; 6164 length 200, angle 18): https://www.h0.eu/en/fleischmann/6157, https://www.h0.eu/en/fleischmann/6164
- Trackplanner Profi catalogue: https://trackplanner.io/en/track-systems/fleischmann-profi
- hpw-modellbahn Profi system overview: https://hpw-modellbahn.de/gleistechnik/gleis03.htm
- de.rec.modelle.bahn threads on curved-switch geometry: https://de.rec.modelle.bahn.narkive.com/ejaHpJHX/geometrie-fleischmann-profi-bogenweiche, https://de.rec.modelle.bahn.narkive.com/tB0atK8i/geometrie-der-bogenweichen-von-fleischmann-profigleis
- 2nd1st dealer listing 6174 W: https://www.2nd1st.eu/h0_fleischmann_6174_w_-_bogenweiche_links_36_

## Open / unconfirmed

1. Outer branch of curved switches 6174/6175 (straight length 60 vs 63.5 mm; possible transition curve).
2. Branch radius of the 6157 three-way switch (assumed R647, as for 6170).
3. 6164 slip-curve geometry and crossing point.
4. Exact identity of the illegible "610□" (6102 vs 6103) and "61□□" (assumed 6138) pieces.
5. 6116 length (100 mm from one source).
6. Track bedding width for rendering.
7. G 10 wagon dimensions.
