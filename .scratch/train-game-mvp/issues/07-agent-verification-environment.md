Type: grilling
Status: resolved
Label: wayfinder:grilling
Blocked by: 02

# Agent verification environment

## Question

How will the agent, working in a Linux Docker container (no GPU, no display), build and launch the game, drive it, and capture screenshots it can inspect to check its work? The user's host is macOS; the container is the agent's only environment.

Cover:
- Display: a virtual X server (Xvfb) vs. SDL's offscreen/dummy video driver; software rendering (Mesa llvmpipe vs. SDL's software renderer).
- Screenshots: grabbed from outside (e.g. `import`/`xwd` on Xvfb) vs. from inside the app (`SDL_RenderReadPixels` → PNG, triggered by a flag or frame count).
- Input: scripted key/mouse events from outside (`xdotool`) vs. an in-app scripted-input/command-line mode (e.g. "press Start, wait N frames, screenshot, press Esc").
- Determinism: fixed timestep or fixed frame count so screenshots are reproducible.
- What the container needs installed, and whether that is captured in a Dockerfile or a setup script in the repo.

Builds on [Choose the tech stack](02-choose-tech-stack.md) (C++20, SDL3 + Dear ImGui, `SDL_Renderer`).

Input from [Layout file format](05-layout-file-format.md): the game loads `gamemaps/default.json` relative to the executable; a command-line override of that path (for test GameMaps) is to be decided here.

Input from [Train movement model](06-train-movement-model.md): the game uses a variable timestep (dt clamped to 0.1 s); exact reproducibility is not a requirement. If screenshots need a predictable train position, decide here on a command-line fixed-dt override (the old "fixed timestep" option above is no longer on the table for the game itself).

## Answer

Resolved 2026-12-14 (grilling). The working rules for build sessions are written up in [`docs/agents/manual-testing.md`](../../../docs/agents/manual-testing.md), with a pointer from `CLAUDE.md`.

**Container facts (2026-12-13):** Ubuntu 26.04, **aarch64**, uid 1000, no sudo; g++ 15.2, git, python3, network access. The user maintains the container's Dockerfile and added the pinned build tools below on request. No X11, Wayland, GL or ImageMagick packages are installed or needed.

**Pinned versions:** CMake **4.5.1** and Ninja **1.13.2** (in the container image, from the official release binaries with sha256 checks). Through FetchContent: SDL **3.4.22** (`release-3.4.22`) and Dear ImGui **1.93.1**.

**Display and rendering:** no X server. SDL's `offscreen` video driver with the `software` renderer (`SDL_VIDEO_DRIVER=offscreen`, `SDL_RENDER_DRIVER=software`). Xvfb + Mesa was rejected: it needs root-installed packages and gives nothing the agent can't already see through in-app screenshots. ImGui's feathered antialiasing is done in geometry, so software-rendered frames are representative of the host's Metal output.

**Build:** `CMakePresets.json` gets a `headless` preset (Ninja, Debug, `SDL_UNIX_CONSOLE_BUILD=ON`, build dir `build/headless/`) and a `default` preset for macOS/Windows (SDL's normal platform backends). Verified on 2026-12-14: on this container SDL 3.4.22 **fails to configure** without the flag ("could not find X11 or Wayland development libraries"); with it, configure succeeds and builds the offscreen driver and the renderer. Separate build dirs also keep a host build and a container build from clashing in a shared checkout.

**Command line (game executable):**
- `--gamemap <path>`: load this GameMap instead of `gamemaps/default.json`. Test GameMaps live in `gamemaps/test/` (R1 oval, Gleisplan outer loop, deliberately broken files for the error popup).
- `--window WxH`: window size; scripted runs default to **800x600** to keep screenshots cheap to inspect.
- `--fixed-dt <seconds>`: replaces the measured frame time. On automatically whenever `--script` is given, default 1/60, so frame counts map to exact train distances and runs are reproducible. Normal play keeps the variable, 0.1 s-clamped timestep from [Train movement model](06-train-movement-model.md).
- `--script "<cmd>; <cmd>; …"`: scripted run. Commands are timed by frame count and run in order. Input is injected as real SDL events (`SDL_PushEvent`), so the same code paths run as for a player:
  - `wait N`: let N frames pass.
  - `key K`: press and release key K (SDL key name, e.g. `Return`, `Escape`).
  - `shot file.png [x y w h]`: write the current frame (or a region of it) as PNG via `SDL_RenderReadPixels` + `SDL_SavePNG` (built into SDL 3.4, so no stb), **and** the state dump to `file.txt` beside it.
  - `dump file.txt`: write only the state dump, for checks that concern state rather than visuals.
  - No `quit` command: the game exits with code 0 after the last command. A malformed script (unknown command, bad argument) prints an error and exits with code **2** before opening a window.
  - No mouse commands yet; added if the camera-controls decision picks mouse panning.
- **State dump:** plain `key=value` lines, e.g. frame, sim time, screen (`menu`/`game`/`error` + message), camera position, the locomotive's piece / entry / exit / s / world x, y / heading / speed.

**Verification practice:** behaviour is checked by unit tests (core library) and dumps first; screenshots only for "does it look right". An image costs roughly w×h/750 tokens (800×600 ≈ 650) and stays in the session's context, so screenshots are cheap but should not pile up.

**Testing log:** every check run in the app leaves a record in the git-ignored `testing-log/` at the repo root: `NNN-slug.md` (sequence continues from the highest number present) with sections **Why**, **Expected**, **Command** (full command line + git commit), **Saw** (written after actually opening the images/dumps), **Verdict** (pass / fail / follow-up), linking its `NNN-slug.png`, `NNN-slug-2.png`, `NNN-slug.txt`. Records are never edited afterwards: a failure stays, and the recheck after the fix is a new record referring back to it. The user reads the log to review what was tested and deletes old records when they pile up.

**Scope change noted here:** no zoom in the first version (the user's earlier "zoom if cheap" is withdrawn); the player can only scroll.
