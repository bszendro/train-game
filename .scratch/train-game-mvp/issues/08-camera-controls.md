Type: grilling
Status: resolved
Label: wayfinder:grilling

# Camera controls

## Question

How does the player scroll the GameMap? Choose the input (arrow keys/WASD, mouse or trackpad drag, edge-pan, or a combination; the user's host is macOS, so trackpad behaviour matters), the pan speed (in screen pixels or world mm per second), the initial camera position when a GameMap loads, and how the camera is clamped to the GameMap's bounds (including a GameMap smaller than the window). The fixed world→screen scale (mm per pixel) must be chosen too, since there is no zoom in v1.

Input from [Agent verification environment](07-agent-verification-environment.md): the test script has only `key` input so far; a mouse-based choice needs a script command too.

## Answer

Resolved 2026-12-15 (grilling).

**Scale:** 1 mm = 1 screen **point** (logical pixel), one constant in code; may be changed after seeing it. The camera position is kept in world mm (y up).

**High pixel density:** windows request high pixel density; world drawing and ImGui are scaled by the display's pixel density, so Retina draws sharp at 2 px/mm. The headless offscreen driver is 1×, so screenshots stay at the `--window` size.

**Input:** same on all three platforms.
- Arrow keys and WASD, held: pan at **1000 pt/s**, diagonal **normalised** (1000 pt/s in every direction), no acceleration. Under the scripted dt of 1/60 s that's 16.67 pt per frame.
- Mouse wheel / trackpad two-finger scroll (`SDL_EVENT_MOUSE_WHEEL`, fractional `x`/`y`): **1 wheel unit = 40 pt**, in the OS's configured scroll direction (natural or traditional); Shift+wheel turns vertical wheel motion into horizontal panning. Precision touchpads (Windows), Wayland and most X11 setups give smooth deltas; otherwise the wheel pans in 40 pt steps.
- No drag, no edge-pan.

**Initial position:** the view centre is put on the locomotive's start point (its bogie's world position from `train.start`), then clamped. The camera never follows the train afterwards.

**Clamping:** the view never shows anything outside [0, w] × [0, h] of the GameMap's declared `size`. On an axis where the GameMap is smaller than the window, the GameMap is centred on that axis and that axis doesn't scroll; the background fills the rest. No extra margin.

**Window:** resizable on the host (default size: Project skeleton). On resize the same world point stays at the view centre, then clamps again.

**Test script and dump** (added to [`docs/agents/manual-testing.md`](../../../docs/agents/manual-testing.md)): `keydown K` / `keyup K` to hold keys over frames; `scroll dx dy` injects a wheel event. The state dump's camera position is `camera_x` / `camera_y`: world mm at the view centre.

**Glossary:** added **Camera**. No ADR: nothing here is hard to reverse.

**Amended 2026-12-15:** the locomotive now has two bogies ([Train movement model](06-train-movement-model.md)); the start point is the **front** bogie's world position (the one `train.start` names), not the box centre.
