Type: prototype
Status: resolved
Label: wayfinder:prototype

# Track and locomotive rendering

## Question

What does the GameMap look like? Settle the rail line width, sleeper length/width/spacing, the arc tessellation in `ImDrawList` (segments per arc or by max error), what is drawn at piece joints, the colours (background, rails, sleepers), and the locomotive box's size and colour (centred between its two bogies, rotated along the line from rear to front bogie; see the 2026-12-15 amendment in [Train movement model](06-train-movement-model.md)), at the fixed scale chosen in [Camera controls](08-camera-controls.md) (1 mm = 1 pt, drawn at 2 px/mm on Retina).

Geometry from [Fleischmann Profi H0 track geometry](03-profi-track-geometry.md) and [Layout representation model](04-layout-representation.md). A prototype rendered headless and inspected via screenshots (see [Agent verification environment](07-agent-verification-environment.md)) gives the user something to react to.

## Answer

Resolved 2026-12-15 (prototype). The user compared three structurally different styles (A "Model", B "Schematic", C "Plan") and picked **A, unchanged**, with **no debug overlay** (C's piece numbers were dropped). Later graphics refinement will probably move to **vector images** instead of procedural drawing; not part of the MVP.

Prototype (primary source, never merged): branch `prototype/track-rendering`, commit `f4fdcfa`, folder `prototypes/track-rendering/` (`main.cpp`, `shots/`). The values below are what it draws. All sizes in world mm; at 1 mm = 1 pt, pixel sizes are mm × pixel density.

**Colours (RGB):** background (felt) 74,102,62 · ballast 138,128,112 · sleepers 78,56,40 · rails 200,200,205 · rail joiners 60,60,64 · locomotive body 150,30,30, outline 20,20,20, cab 200,70,60.

**Draw order:** background → ballast → sleepers → rails → rail joiners → locomotive.

**Track (per path, drawn for every placed piece):**
- **Ballast:** a 40 mm wide stroke along the path centreline.
- **Sleepers:** filled rectangles 30 mm across × 3 mm along the track (≈ H0 scale of 2.6 m × 0.26 m), nominal pitch 7.5 mm. Per path: n = max(1, ⌊length / 7.5⌋), sleeper i centred at t = (i + 0.5) / n, so they are evenly spaced inside each piece and the spacing breaks slightly at a joint.
- **Rails:** two strokes offset ±8.25 mm (gauge 16.5 / 2) from the centreline, 1 mm wide.
- **Strokes:** line widths are clamped to at least 1 px.
- **Arcs:** `PathArcTo` with `num_segments = 0`, i.e. tessellated by ImGui's `style.CircleTessellationMaxError` (default 0.30 px), then `PathStroke`. Screen y is flipped, so world angles are negated.
- **Joints:** a rail joiner on each rail at each joint, a filled rectangle 5 mm along × 1.6 mm across. Drawn once per connected joint pair (the prototype drew it at every piece's joint A, which covers each joint of a closed loop once).
- **Switches:** not covered; switch-specific drawing comes with switch behaviour.

**Locomotive** (two bogies, see the 2026-12-15 amendment in [Train movement model](06-train-movement-model.md)):
- **Body:** 190 × 36 mm filled rectangle with a 1 mm outline, centred on the midpoint of the two bogie points and rotated along the line from the rear bogie to the front one.
- **Cab:** a 40 × 30 mm lighter rectangle centred 70 mm ahead of the body centre.
- **No bogie dots:** the prototype's white bogie dots were for inspection only.
