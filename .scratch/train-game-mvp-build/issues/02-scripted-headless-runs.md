# 02: Scripted headless runs with screenshots

**What to build:** the agent can run the game in the container with no display, drive it with a script and see what it shows, as settled in [Agent verification environment](../../train-game-mvp/issues/07-agent-verification-environment.md). A scripted run of the empty window writes a felt-green PNG and a state dump, and the run is recorded in `testing-log/`.

**Blocked by:** 01 (Build and core tests)

**Status:** resolved

- [x] Runs headless with SDL's `offscreen` video driver and `software` renderer; no X server needed
- [x] `--window WxH` sets the window size; scripted runs default to 800×600
- [x] `--script "<cmd>; …"` uses the core parser; `wait N`, `shot file.png [x y w h]` (PNG via `SDL_RenderReadPixels` + `SDL_SavePNG`, plus the dump to `file.txt` beside it) and `dump file.txt` work; commands are timed by frame count
- [x] `--fixed-dt` is not needed yet, but a scripted run already advances sim time by a fixed 1/60 s per frame
- [x] The game exits with code 0 after the last command; a malformed script prints an error and exits with code 2 before opening a window
- [x] The state dump has plain `key=value` lines with at least `frame` and `time`; later tickets add fields
- [x] `docs/agents/manual-testing.md` matches what was built (adjust it if a detail had to change)
- [x] A `testing-log/` record shows a scripted run whose screenshot was opened and is felt green, and whose dump has the expected frame count; another run shows exit code 2 for a bad script

## Comments

Resolved on branch `integration/train-game-mvp-build`; all acceptance boxes verified.
- Records: `testing-log/001-scripted-run-felt-green.md`, `testing-log/002-bad-script-exit-2.md` (git-ignored).
