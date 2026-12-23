# 02: G250 drawn from its PNG, with the calibration overlay

**Status:** ready-for-agent

**Blocked by:** 01

**What to build:** every placed G250 is drawn from `assets/track/G250.png`, with the thin procedural overlay on top, toggled with O. See [the spec](../spec.md), decisions 1 and 5–9.

- [ ] First: a quick headless check that the software renderer (`SDL_RENDER_DRIVER=software`) draws an ImGui texture; if it can't, stop and report
- [ ] `G250.png` moved from the repo root to `assets/track/G250.png`; `assets/` copied next to the executable like `gamemaps/`
- [ ] Loaded with `SDL_LoadPNG` into an SDL texture at startup; the hard-coded G250 image record (2241x415, joint A (58.5, 199), heading 12, 2123/250 px/mm)
- [ ] Drawn with `AddImageQuad` at the corners from ticket 01, after the ballast pass and before sleepers; a G250 drawn from its image gets no procedural ballast or sleepers
- [ ] Overlay over each image-drawn piece: procedural rails, 32.8 mm Body outline, joint ticks, as thin lines; key O toggles it, starting on
- [ ] Missing or unreadable PNG: a warning on stderr, G250 drawn procedurally
- [ ] New `gamemaps/test/g250-image.json`: G250s at 0°, 45° and 90°, each joined to a curve and other pieces
- [ ] Manual checks in `testing-log/`: whole frame and joint close-ups of `g250-image.json` and `default.json`, overlay on and off; a run with the PNG missing
