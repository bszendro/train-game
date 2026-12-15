Type: prototype
Status: open
Label: wayfinder:prototype

# Track and locomotive rendering

## Question

What does the GameMap look like? Settle the rail line width, sleeper length/width/spacing, the arc tessellation in `ImDrawList` (segments per arc or by max error), what is drawn at piece joints, the colours (background, rails, sleepers), and the locomotive box's size and colour (centred on its bogie, rotated to the facing heading), at the fixed scale chosen in [Camera controls](08-camera-controls.md) (1 mm = 1 pt, drawn at 2 px/mm on Retina).

Geometry from [Fleischmann Profi H0 track geometry](03-profi-track-geometry.md) and [Layout representation model](04-layout-representation.md). A prototype rendered headless and inspected via screenshots (see [Agent verification environment](07-agent-verification-environment.md)) gives the user something to react to.
