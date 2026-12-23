# 02: G250 drawn from its PNG, with the calibration overlay

**Status:** resolved

**Blocked by:** 01

**What to build:** every placed G250 is drawn from `assets/track/G250.png`, with the thin procedural overlay on top, toggled with O. See [the spec](../spec.md), decisions 1 and 5–9.

- [x] First: a quick headless check that the software renderer (`SDL_RENDER_DRIVER=software`) draws an ImGui texture; if it can't, stop and report
- [x] `G250.png` moved from the repo root to `assets/track/G250.png`; `assets/` copied next to the executable like `gamemaps/`
- [x] Loaded with `SDL_LoadPNG` into an SDL texture at startup; the hard-coded G250 image record (2241x415, joint A (58.5, 199), heading 12, 2123/250 px/mm)
- [x] Drawn with `AddImageQuad` at the corners from ticket 01, after the ballast pass and before sleepers; a G250 drawn from its image gets no procedural ballast or sleepers
- [x] Overlay over each image-drawn piece: procedural rails, 32.8 mm Body outline, joint ticks, as thin lines; key O toggles it, starting on
- [x] Missing or unreadable PNG: a warning on stderr, G250 drawn procedurally
- [x] New `gamemaps/test/g250-image.json`: G250s at 0°, 45° and 90°, each joined to a curve and other pieces
- [x] Manual checks in `testing-log/`: whole frame and joint close-ups of `g250-image.json` and `default.json`, overlay on and off; a run with the PNG missing

## Comments

**2026-12-23 (agent):** Done on branch `ticket-02-g250-png`. Notes:

- The software renderer draws ImGui textures fine (`testing-log/001`): `SDL_LoadPNG` gives ABGR8888, `SDL_CreateTextureFromSurface` + `AddImageQuad` render with alpha.
- Joint B lands on the overlay's tick: the scale 2123 px / 250 mm maps the image's rail ends (x 58.5 and 2181.5) exactly onto joints A and B. Measured in the overlay-off close-ups the image's ballast end is within 1 px (0.5 mm) of the joint at 0° and 90° B, about 1.5 px short at 90° A (the PNG's ragged last ballast column). The image's rails sit ≈ 0.3 mm inside the cyan overlay rails (15.8 vs 16.5 mm gauge), and its ballast overhangs the Body outline unevenly (38.4 mm, 1 mm off-centre): the image flaws the spec lists.
- Beyond the ticket's wording: an image-drawn G250 also gets no procedural *rails* (they would hide the image's rails; the overlay draws thin ones instead). Buffer beams and joiners still draw on top.
- The neighbouring pieces' procedural sleepers draw over the image's ends (images come before the sleepers pass, as decision 7 says); visible where a switch's diverging route crosses a G250 in default.json's rows.
- The dump gained `piece_images=` and `overlay=` lines (documented in `docs/agents/manual-testing.md`).
- Checks: `testing-log/001`–`004` (texture check, g250-image.json, default.json, PNG missing).
