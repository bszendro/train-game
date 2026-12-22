# 01: The world is drawn at 1 mm = 2 pt

**Status:** resolved

**Goal:** every dimension of the GameMap on screen is twice as large: the fixed scale goes from 1 mm = 1 pt to 1 mm = 2 pt.

**Decisions** (grilled 2026-12-22):

- One fixed constant, `kPointsPerMm = 2`, in `camera.hpp`. No zoom control for the player; the Camera stays "scrolled, never zoomed".
- Only the world grows (background, track, drive boxes, locomotive). ImGui menus, buttons and popups keep their size.
- Pan speeds stay in screen points (`keyPanSpeed` 1000 pt/s, `wheelUnit` 40 pt), so panning feels the same on screen and covers half the track.
- Units stay as they are: `click x y` in window points, `camera_x`/`camera_y` in world mm. The dump gains `points_per_mm=2`. The click-to-world formula in `docs/agents/manual-testing.md` divides by the scale. Old `testing-log/` records are history and stay untouched.
- Every world size scales evenly (1 mm rails become 2 pt). The arc tessellation tolerance stays in pixels.
- Default window stays 1280x800 (800x600 in scripted runs); no window logic changes.
- No new ADR: the MVP's Camera controls ticket already left the scale open to change. Comments in `camera.hpp` and `track_draw.hpp` and the Camera glossary entry are updated.

## Tasks

- [x] Core, test-first: the camera's clamping, panning and `screenToWorld` work at a given points-per-mm scale; `describe` prints `points_per_mm`
- [x] Game: `main.cpp` and `track_draw.cpp` draw and hit-test at `kPointsPerMm`
- [x] Docs: glossary Camera entry, `manual-testing.md` click formula and pan examples, header comments
- [x] `testing-log/` records 172 (drawing at 2x; its click target was stale) and 173 (a click on a drive box still throws its switch)

## Comments

- 2026-12-22: `Camera` now carries `pointsPerMm`, set by `makeCamera(..., kPointsPerMm)`; drawing reads it from the camera (`DrawTarget::pointsPerMm`), so `kPointsPerMm` in `camera.hpp` is the only place the scale is set. Docs refer to the constant and the dump's `points_per_mm`, never to the number.
