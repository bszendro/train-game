# Spec: track pieces drawn from images (G250 first)

Settled in a grilling session on 2026-12-22. The build tickets are in `issues/`, numbered in dependency order. Terms follow `GLOSSARY.md`.

## Problem

Every track piece is drawn procedurally (ballast strokes, sleeper quads, rail lines in `game/src/track_draw.cpp`). The goal is to draw pieces from transparent PNG images instead, one piece type at a time. The first is the G250 straight piece, from `G250.png` (2241x415 RGBA), now in the repo root. For a prototype stage, each image is drawn with a thin procedural overlay on top so you can see how well it lines up with the piece's real geometry. Once the image is correct, the overlay for that piece goes.

## Facts measured in G250.png

Pixel coordinates, y down. Opaque ballast x 59–2181, y 44–370. Rails: top centre y ≈ 132, bottom centre y ≈ 266.5, so the centreline is y ≈ 199. Rail and ballast ends: x ≈ 58.5 and x ≈ 2181.5.

At 2123 px for 250 mm (≈ 8.49 px/mm), the image's ballast is ≈ 38.4 mm wide (Body: 32.8 mm), its rail centres are ≈ 15.8 mm apart (procedural: 16.5 mm), and its rails sit ≈ 1 mm (8 px) off the middle of its ballast. These are flaws in the image, to be fixed by re-exporting it, not in code.

## Decisions

1. **Scope.** Only placed pieces of piece type `G250` are drawn from an image. Switch straight paths (W15L, …), GK15L/R and everything else stay procedural.
2. **Placed by joint A and a scale** (revised 2026-12-23, replacing a two-joint fit that couldn't place a buffer stop). An image record gives joint A's pixel, the heading joint A points out of the image (0..23 in 15° steps, counter-clockwise as seen on screen; 12 = left) and a scale in px/mm. The image is turned and scaled so its joint A lies on the placed piece's joint A, pointing the same way; the scale is the same both ways. Image y is down and world y is up, so the mapping flips y exactly once. Joint B (and any other joint) lands wherever the scale puts it; the overlay shows how far off it is, and the fix is to correct the scale or the image. The heading is a 15° step index like `ExactPose::heading`; pixel positions and the scale are plain doubles, as they are measured by hand.
3. **The image record is hard-coded** in the game for now: file name, image size, joint A pixel, its heading and the scale. For G250: 2241x415, joint A (58.5, 199), heading 12, 2123/250 px/mm. It moves to a data file (e.g. a JSON beside the PNGs) when the second image arrives.
4. **The mapping is pure geometry in `train_core`**: `placeImage(PieceImage, JointPose)` in `piece_image.hpp` returns the image's four world corners. Built test-first (`docs/agents/unit-testing.md`) on the test catalog. No SDL, no ImGui.
5. **Loading and drawing.** SDL 3.4's `SDL_LoadPNG` loads the image into an SDL texture, which is drawn with `ImDrawList::AddImageQuad` at the corners from decision 4. No new dependency.
6. **Asset location.** `G250.png` moves to `assets/track/G250.png` and is committed. `assets/` is copied next to the executable the way `gamemaps/` is. If the file is missing or won't load: print a warning to stderr and draw G250 procedurally. No error popup.
7. **Layering.** `drawTrack` draws in global passes (ballast, sleepers, rails, buffer beams, joiners). Images are drawn after the ballast pass and before the sleepers. A G250 drawn from its image gets no procedural ballast, sleepers or rails (its rails are the image's; the overlay draws thin ones while it is on; settled 2026-12-23). Joiners still draw on top at every connection.
8. **Calibration overlay.** Over each image-drawn piece, thin lines: the procedural rails, the 32.8 mm Body outline and a tick at each joint. Key **O** on the game screen toggles it, starting on.
9. **Manual checks** (`docs/agents/manual-testing.md`). First, confirm that the headless software renderer draws ImGui textures. Then a new test map, `gamemaps/test/g250-image.json` (G250s at 0°, 45° and 90°, each joined to a curve and other pieces), plus `default.json`: whole-frame shots, joint close-ups (`shot … x y w h`) with the overlay on and off, and a run with the PNG missing. All are recorded in `testing-log/`. My pass means the joints land on the overlay's joint ticks. Whether the art looks right is the user's call.
10. **Removing the procedural G250** is its own later ticket (03). It's ready when joint close-ups at 0°, 45° and 90° show the image's rails on the overlay's rail lines within about 1 px and the user has approved the look. It removes the G250's overlay only; the overlay feature stays for the next piece's image.
11. **Docs.** No ADR yet: one ("track pieces drawn from images") is written once the prototype proves the approach. New glossary terms, if any, come with ticket 03.

## Out of scope

- Images for any other piece type.
- Fixing the image's proportions (done by the user in their drawing tool).
- A data-file format for image records.
- Mipmaps or resampling: the texture is shrunk about 2x on screen, and linear filtering handles that.
