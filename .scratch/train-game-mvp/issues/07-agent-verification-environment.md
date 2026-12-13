Type: grilling
Status: open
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
