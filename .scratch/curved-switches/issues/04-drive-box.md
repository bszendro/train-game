# 04: Drive box: drawn and clicked

**What to build:** every switch has a grey drive box with a black knob beside it, like the drive of the electrically operated 6176/6177 in the official Fleischmann Profi track reference. Left-clicking the box throws the switch, unless the locomotive has a bogie on it. See [the spec](../spec.md#the-drive-box).

**Blocked by:** 02 (Curved switch piece types on the track)

**Status:** resolved

- [x] The box's position and size (about 50 × 14 mm, convex side, beside the root half, clear of the ballast) are fixed per piece type in its local frame and mirrored for 6175; there is no map file field
- [x] Core, test-first: a world point hits the box of a placed switch, with a few mm of slack (also under rotation and mirroring); pure maths, no SDL
- [x] Core, test-first: the throw request flips B ↔ C, and is refused while either bogie is on that switch
- [x] Drawn over the track and under the locomotive: a grey box with a small black knob, toward the track in state B and away from it in state C; no route highlighting, no hover effect
- [x] Input: a left mouse click on the game screen is mapped through the camera to world mm and throws the switch whose box it hits; other clicks do nothing
- [x] Script: `click <x> <y>` (window points) sends a left click; documented in `docs/agents/manual-testing.md`; a malformed `click` exits 2 like other bad scripts
- [x] `testing-log/` record: clicking the box flips the dump line and moves the knob (screenshots of both states, cropped close); a click while the locomotive is on the switch changes nothing; a click next to the box but off it changes nothing

## Answer

Resolved in 45abc2c and dc06d11. `core/include/train/drive_box.hpp`, `click` script command. Checks: `testing-log/060`-`065`. Code review fixes: 41f658d.
