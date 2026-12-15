# 07: Camera scrolling

**What to build:** the player scrolls the GameMap with the arrow keys, WASD or the mouse wheel / trackpad. The view starts centred on the locomotive and never goes past the GameMap's edges. The window can be resized and draws sharp on high-density displays. As settled in [Camera controls](../../train-game-mvp/issues/08-camera-controls.md).

**Blocked by:** 06 (The locomotive runs laps)

**Status:** ready-for-agent

- [ ] Core, test-first (item 9 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md)): camera position in world mm at the view centre; clamping to [0, w] × [0, h]; centring on an axis where the GameMap is smaller than the window; keeping the centre on resize; key panning with diagonal normalisation; wheel panning. Pan speeds (1000 pt/s, 40 pt per wheel unit) in one named settings struct, passed in as parameters
- [ ] Arrow keys and WASD held pan at 1000 pt/s; wheel / trackpad scroll (fractional deltas, the OS's scroll direction) pans 40 pt per unit; Shift turns vertical wheel motion into horizontal panning; no drag, no edge-pan
- [ ] On Start the view centre is put on the front bogie's start point, then clamped; the camera doesn't follow the train
- [ ] High pixel density requested; world drawing and ImGui scaled by the display's pixel density
- [ ] On resize the same world point stays at the view centre, then clamps again
- [ ] Script commands `keydown K`, `keyup K` and `scroll dx dy` (parser test-first in core); dump adds `camera_x` / `camera_y`
- [ ] `testing-log/` records: holding Right for 60 frames moves `camera_x` by 1000 mm (unless clamped); diagonal panning is normalised; scrolling past an edge stops at the clamp; a GameMap smaller than the window stays centred on that axis; screenshots before and after a pan
