# 03: Remove the procedural overlay from G250

**Status:** needs-info

**Blocked by:** 02

**What to build:** G250 is drawn from its image alone. See [the spec](../spec.md), decision 10.

**Ready when:** joint close-ups at 0°, 45° and 90° show the image's rails on the overlay's rail lines within about 1 px (with the image re-exported as needed and its record updated), and the user has approved the look in the screenshots. Until then this waits on the user.

- [ ] The G250's overlay drawing removed; the overlay feature and the O toggle stay for the next piece's image
- [ ] Manual check in `testing-log/`: `g250-image.json` and `default.json` without the overlay
- [ ] Decide on an ADR ("track pieces drawn from images") and any glossary terms
