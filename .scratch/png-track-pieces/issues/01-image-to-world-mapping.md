# 01: Place a piece image by its joint A

**Status:** resolved

**What to build:** a pure function in `train_core` that places a piece image in the world, given its image record (size, joint A pixel, joint A heading, px/mm) and the placed piece's joint A pose. See [the spec](../spec.md), decisions 2–4. Test-first with the `tdd` skill and the tolerance helpers, on the test catalog.

- [x] `PieceImage`, `ImageCorners` and `placeImage` in `core/include/train/piece_image.hpp` / `core/src/piece_image.cpp`
- [x] Test: corners around joint A at a known pose, as hand-worked literals (y flip, joint off the image's middle)
- [x] Test: on an `S100` turned 90° and 15°, the image's joint B pixel lands on `layout.jointPose` of B
- [x] Test: at 2 px/mm the image is placed at half the size
- [x] Test: an image whose joint A points down (heading 18) gives the same placement as the same image turned

## Comments

- 2026-12-23: The interface changed from the first draft (fit by joints A and B) to joint A pose + scale, so a buffer stop's image can be placed too. Each test was checked against a deliberate break of the code: a swapped rotation sign, the heading ignored, the y flip reversed, the scale left out. Every break fails at least one test. A swapped rotation sign is caught only by the heading test, because the joint B pixel lies on the centreline.
