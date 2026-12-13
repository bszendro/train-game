Type: research
Status: resolved
Label: wayfinder:research

# Fleischmann Profi H0 track geometry

## Question

What is the exact geometry of the Fleischmann Profi track (H0) piece types in `Gleisplan.jpg`?

- MVP pieces (straight and curve): 6101, 6120, 6125, 6122, 6127, and any other plain straight/curve in the plan (e.g. the short straights printed as "610x" / "61xx" whose last digits are illegible: identify likely candidates such as 6102/6103/6106/6107/6110).
- For switch-readiness only: 6170/6171 (switches), 6174/6175 (curved switches), 6157 (double slip or crossing?), 6164, 6114, 6116 (buffer stop). Endpoint positions and angles relative to the piece origin are what matter.

For each: straight length; curve radius and arc angle; for switches, every endpoint's position and heading. Note the track gauge and centre-to-centre spacing between parallel tracks (R1/R2 spacing).

Verify against the plan: does the outer loop (6125 ×?, 6127, 6122, 6101 ×10, …) close with no gap given these numbers, and does the overall footprint match 288 × 95 cm? Show the arithmetic.

Also gather typical H0 rolling-stock dimensions: locomotive and wagon length over buffers, and bogie/axle spacing, enough to choose sensible MVP defaults.

## Answer

Gauge 16.5 mm. Parallel spacing 63.5 mm (= R2 − R1). Each piece's origin is endpoint A at (0,0) heading 0°; y is to the left (mirror for right-hand pieces). Units are mm.

| Piece type | Kind | Length / radius + angle | Endpoints besides A (x, y, heading) |
|---|---|---|---|
| 6101 | straight | 200 | (200, 0, 0°) |
| 6102 / 6103 | straight | 105 / 100 | (105 or 100, 0, 0°) |
| 6114 | straight (uncoupler) | 100 | (100, 0, 0°) |
| 6116 | buffer stop | 100 (unconfirmed) | none (dead end) |
| 6120 | curve R1 | 356.5, 36° | (209.545, 68.085, 36°) |
| 6122 | curve R1 | 356.5, 18° | (110.164, 17.452, 18°) |
| 6125 | curve R2 | 420, 36° | (246.870, 80.215, 36°) |
| 6127 | curve R2 | 420, 18° | (129.787, 20.560, 18°) |
| 6138 | counter-curve (likely the illegible "61□□") | 647, 18° | (199.934, 31.666, 18°) |
| 6170 / 6171 | switch L/R | 200 straight + R647 18° branch | (200, 0, 0°); (199.934, ±31.666, ±18°) |
| 6157 | three-way switch | 200 + two R647 18° branches (branch radius assumed) | (200,0,0°); (199.934, ±31.666, ±18°) |
| 6164 | double slip | 200 straight × 210 diagonal, 18° | (±100, 0); ±(99.861, 32.447) |
| 6174 / 6175 | curved switch L/R | inner R1 36°; outer = ~60–63.5 straight + R1 36° (unconfirmed) | (209.545, ±68.085, ±36°); (≈273, ±68.085, ±36°) |

**Loop closure:** the plan's outer loop has 2000 mm straights top and bottom, and each end is 6125, 6125, 6127, 6122, 6174/6175 outer branch, 6125 = 180°. It does **not** close exactly: there is a ≈13 mm x-gap (6.55 mm per end), and the bottom spacing comes out at 72.5 mm instead of 63.5. Real track absorbs this in joint play. For the MVP acceptance loop, use 6125, 6125, 6127, 6127, 6125, 6125 per end (pure R2) and 6101s for the switch straights. That loop closes exactly, with a centreline of 2840 × 840 mm, which fits 288 × 95 cm. Rolling-stock defaults: locomotive 190 mm long with points 100 mm apart; wagon 105/46 mm (2-axle) or 264/190 mm (coach).

[findings](../research/profi-track-geometry.md)
