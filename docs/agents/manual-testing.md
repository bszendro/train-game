# Manual testing

How to run the game in this Linux container (no display, no GPU), check a feature in the running app, and record the check for the user to review. Unit tests on the core library come first ([unit-testing.md](unit-testing.md)). A check in the app covers what unit tests can't reach: screens, input, drawing.

The flags and script commands below are part of the MVP spec ([Agent verification environment](../../.scratch/train-game-mvp/issues/07-agent-verification-environment.md)). If one is missing, build it before relying on it.

## 1. Build headless

```
cmake --preset headless
cmake --build --preset headless
```

In this container, always use the `headless` preset. It sets `SDL_UNIX_CONSOLE_BUILD=ON`, because SDL fails to configure here without X11/Wayland headers, and it builds into `build/headless/`. The `default` preset is for macOS and Windows hosts.

## 2. Run a script

```
SDL_VIDEO_DRIVER=offscreen SDL_RENDER_DRIVER=software \
  build/headless/model_train --gamemap gamemaps/test/r1-oval.json \
  --script "wait 30; key Return; wait 120; shot testing-log/007-loco-on-oval.png"
```

- `--gamemap <path>`: the GameMap to load (default `gamemaps/default.json`). Test GameMaps, broken ones included, live in `gamemaps/test/`.
- `--window WxH`: window size, 800x600 by default in scripted runs.
- `--fixed-dt <s>`: time step per frame. `--script` sets it to 1/60, so N frames always move the train the same distance.
- `--script`: commands separated by `;`, run in order, timed in frames:
  - `wait N`: let N frames pass.
  - `key K`: press and release a key, using SDL key names (`Return`, `Escape`, …; `LShift` and `RShift` for the Shift keys, since SDL's names have a space).
  - `keydown K` / `keyup K`: press or release a key on its own, to hold it over several frames (e.g. `keydown Right; wait 60; keyup Right` pans the view 1000 pt, which is 1000 / `points_per_mm` mm).
  - `scroll dx dy`: inject a mouse-wheel / trackpad scroll event (fractional units; 1 unit = 40 pt of panning, 40 / `points_per_mm` mm).
  - `click x y`: a left click at window point (x, y), from the top left. On the game screen it throws the switch whose drive box is there. The world point shown at (x, y) is (`camera_x` + (x − width/2) / `points_per_mm`, `camera_y` − (y − height/2) / `points_per_mm`), with `points_per_mm` from the dump (the game's fixed scale, `kPointsPerMm` in `camera.hpp`).
  - `shot file.png [x y w h]`: save the frame (or a region) as PNG, plus the state dump as `file.txt` beside it.
  - `dump file.txt`: save the state dump only.

Frame timing: commands before the first `wait` run on frame 0, and `wait N` resumes on frame N counted from the frame it ran on, so `wait 30; dump f.txt` writes `frame=30`, `time=0.500000`. A `shot` captures the frame drawn just before it. The state dump so far has `frame` and `time` (sim seconds); later tickets add fields.

The game exits with code 0 after the last command. A malformed script, an unknown key name, a bad `--window` or an unknown argument prints an error and exits with code 2 before opening a window. A failed `shot`/`dump` (unwritable file, region outside the frame) exits 1.

## 3. Check: state first, pixels second

Read the `.txt` dump for anything that is a fact about state: the current screen, the error message, `piece_images` (the piece types drawn from an image; `none` if their PNGs didn't load) and `overlay` (`on`/`off`, toggled with O on the game screen), the camera (`camera_x`, `camera_y`: world mm at the centre of the view; `points_per_mm`: window points per mm), the locomotive's front bogie piece / s / position / heading and its rear bogie position, speed. Open the PNG only when the question is how something *looks*. Every image stays in your context for the rest of the session. Crop to the region in question with `shot … x y w h` whenever the whole frame isn't needed.

## 4. Record every check in `testing-log/`

`testing-log/` at the repo root is git-ignored. The user reads it to see what was tested and how. Every run of the app that checks something gets a record, whether it passes or fails:

- Name: `NNN-slug.md`, where NNN is one more than the highest number already in the folder (zero-padded to three digits) and the slug says what is checked, e.g. `012-esc-returns-to-menu.md`.
- Name the script's outputs after the record: `NNN-slug.png`, `NNN-slug-2.png`, `NNN-slug.txt`.
- Sections:
  - **Why**: the feature or bug being checked.
  - **Expected**: what the screen and state should show. Write it before running.
  - **Command**: the full command line and the output of `git rev-parse --short HEAD` (append `+dirty` if the tree has uncommitted changes).
  - **Saw**: what the images and dumps actually show, written after opening them.
  - **Verdict**: pass, fail, or follow-up, plus links to the output files.

Records are append-only. After a failure, fix the code and recheck in a new record whose **Why** names the failed one (e.g. "recheck of 004 after fixing the heading sign"). The log then reads as failure → fix → pass.

A check is done when its record exists with **Saw** and **Verdict** filled in from the actual outputs.
