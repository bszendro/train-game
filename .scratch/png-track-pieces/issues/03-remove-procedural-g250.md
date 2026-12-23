# 03: Remove the procedural overlay from G250

**Status:** resolved

**Blocked by:** 02

**What to build:** G250 is drawn from its image alone. See [the spec](../spec.md), decision 10.

**Ready when:** joint close-ups at 0°, 45° and 90° show the image's rails on the overlay's rail lines within about 1 px (with the image re-exported as needed and its record updated), and the user has approved the look in the screenshots. Until then this waits on the user.

- [x] The G250's overlay drawing removed; the overlay feature and the O toggle stay for the next piece's image
- [x] Manual check in `testing-log/`: `g250-image.json` and `default.json` without the overlay
- [x] Decide on an ADR ("track pieces drawn from images") and any glossary terms

## Comments

- 2026-12-23: Ready. The user approved the look from the ticket 02 screenshots (testing-log/002, 003). The image's rails sit about 0.3 mm (≈0.6 px) inside the overlay's rail lines, within the 1 px bound; the image was not re-exported, so its record is unchanged.
- 2026-12-23: Done. Each image record now says whether its image is still `calibrating` (`TrackImage::calibrating`, set in `kPieceImageFiles`); the overlay is drawn only over pieces whose image is, and G250's is `false`. Key O and the overlay code stay for the next image. Manual check: testing-log/006 (both maps, O on and off, close-ups at 0°, 45°, 90°: no overlay, frames with O off pixel-identical to 002/003). ADR: `docs/adr/0005-track-pieces-drawn-from-images.md`. Glossary: added **Piece image** and **Calibration overlay**, the two terms the spec, code and dump use for this.
