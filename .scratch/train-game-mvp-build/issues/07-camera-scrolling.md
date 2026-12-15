# 07: Camera scrolling

**What to build:** the player scrolls the GameMap with the arrow keys, WASD or the mouse wheel / trackpad. The view starts centred on the locomotive and never goes past the GameMap's edges. The window can be resized and draws sharp on high-density displays. As settled in [Camera controls](../../train-game-mvp/issues/08-camera-controls.md).

**Blocked by:** 06 (The locomotive runs laps)

**Status:** resolved

- [x] Core, test-first (item 9 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md)): camera position in world mm at the view centre; clamping to [0, w] × [0, h]; centring on an axis where the GameMap is smaller than the window; keeping the centre on resize; key panning with diagonal normalisation; wheel panning. Pan speeds (1000 pt/s, 40 pt per wheel unit) in one named settings struct, passed in as parameters
- [x] Arrow keys and WASD held pan at 1000 pt/s; wheel / trackpad scroll (fractional deltas, the OS's scroll direction) pans 40 pt per unit; Shift turns vertical wheel motion into horizontal panning; no drag, no edge-pan
- [x] On Start the view centre is put on the front bogie's start point, then clamped; the camera doesn't follow the train
- [x] High pixel density requested; world drawing and ImGui scaled by the display's pixel density
- [x] On resize the same world point stays at the view centre, then clamps again
- [x] Script commands `keydown K`, `keyup K` and `scroll dx dy` (parser test-first in core); dump adds `camera_x` / `camera_y`
- [x] `testing-log/` records: holding Right for 60 frames moves `camera_x` by 1000 mm (unless clamped); diagonal panning is normalised; scrolling past an edge stops at the clamp; a GameMap smaller than the window stays centred on that axis; screenshots before and after a pan

## Answer

Resolved. Core: `core/include/train/camera.hpp` / `core/src/camera.cpp` (Camera as the view-centre world point in mm, `makeCamera` = centre then clamp, `resizeView`, `panByKeys` with diagonal normalisation, `panByWheel` with Shift turning vertical into horizontal, `describe` for the dump; pan speeds in `CameraSettings` {1000 pt/s, 40 pt per wheel unit} passed as a parameter), tests in `core/tests/camera_tests.cpp` (clamping, centring on a too-small axis, resize, key and wheel panning, with test-only speeds). The script parser already had `keydown` / `keyup` / `scroll` with tests from an earlier ticket (`script_tests.cpp`), so nothing new was needed there. Game: `game/src/main.cpp` tracks held keys (arrows, WASD, Shift) from key events, applies wheel events, pans each frame with the frame's dt, centres on the front bogie's start at Start (map middle if the GameMap has no train), re-clamps against the current window size every frame (resize), dumps `camera_x` / `camera_y` on the game screen; `track_draw.*` now draws around the camera centre instead of the map centre. High pixel density was already requested; ImGui's SDL3 backend scales by the display's pixel density and the world drawing uses it for 1 px minimum strokes. Wheel direction: SDL's `wheel.x` / `wheel.y` as delivered (already in the OS's scroll direction), positive y pans up; with Shift, positive y pans left. Script key names gained `LShift` / `RShift` (SDL's "Left Shift" has a space); noted in `docs/agents/manual-testing.md`. New test GameMap `gamemaps/test/wide-oval.json` (r1-oval on 4000 x 2000 mm) to scroll without clamping. Manual checks: `testing-log/020`-`025` (1000 mm in 60 frames, diagonal, wheel and Shift, edge clamps, GameMap smaller than the window, before/after screenshots). Resizing a live window cannot be driven headless; it is covered by the core unit tests only.
