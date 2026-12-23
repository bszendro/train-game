# Track pieces drawn from images, one piece type at a time

Track pieces were all drawn procedurally (ballast, sleepers and rails stroked along their paths). A piece type can now be drawn from a piece image instead: a transparent PNG placed by its joint A and a scale, so the geometry stays the exact system's ([ADR-0003](0003-exact-track-system.md)) and the image only has to agree with it. The G250 prototype proved this (its rails land within about 1 px of the procedural ones and the user approved the look), so piece types move to images one at a time while the rest stay procedural. See [the spec](../../.scratch/png-track-pieces/spec.md).

## Consequences

- The image never moves a joint. It is turned and scaled so its joint A lies on the placed piece's joint A; any other joint lands where the scale puts it. A mismatch is fixed by correcting the image or its record, not the geometry. The mapping (`placeImage`) is pure geometry in `train_core`, unit-tested.
- A piece drawn from an image gets no procedural ballast, sleepers or rails. Images go over the ballast pass and under the sleepers; joiners and buffer beams still draw on top.
- While a piece type's image is being lined up, its record is marked calibrating and the calibration overlay (key O) draws its procedural rails, Body outline and joint ticks over it. Once the image is approved the mark is dropped, as for G250. The overlay stays for the next image.
- An image that is missing or won't load prints a warning and its piece type is drawn procedurally, so the procedural drawing stays as the fallback.
- Image records are hard-coded in `game/src/piece_images.cpp` for now; they move to a data file when the second image arrives.
