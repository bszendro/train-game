Type: research
Status: resolved
Label: wayfinder:research

# Tech stack options for a small native 2D game

## Question

Which cross-platform (Windows/Linux/macOS), non-web options fit this MVP best, and what does each cost to learn versus what it gives for free? Candidates at least: C++ with raylib; C++ with SDL3 (+ Dear ImGui); C++ with SFML 3; C/C++ with sokol; Rust with macroquad or Bevy; Godot (GDScript/C#); and anything else that stands out (e.g. Odin + raylib, LÖVE).

For each, gather facts on:
- Build/setup effort across the three platforms (CMake/FetchContent, cargo, etc.).
- Antialiased 2D vector drawing: thick lines, arcs/curves, rotated rounded rectangles.
- 2D camera with pan/zoom.
- Immediate-mode or built-in UI good enough for a Start/Quit menu and a modal error message box.
- Reading a hand-edited text file (JSON/TOML/YAML) — library availability.
- Maturity, docs, licence, and the size of the learning curve for someone fluent in C++.

End with a comparison table and a short recommendation, but leave the decision to [Choose the tech stack](02-choose-tech-stack.md).

## Answer

Checked 2026-12-08 against official repos, headers and docs. Versions: raylib 6.2, SDL 3.4.22, Dear ImGui 1.93.1, SFML 3.1.0, Godot 4.7.2, Bevy 0.20.1, macroquad 0.4.16, LÖVE 11.5.

What the comparison table shows:
- **raylib** is the easiest to set up (CMake FetchContent) and has a built-in `Camera2D`. `DrawLineEx`/`DrawRing` cover thick lines and arcs, antialiasing comes only from MSAA, and a rotated rounded rectangle needs a small rlgl/polygon workaround.
- **SDL3 + Dear ImGui** draws the world with ImDrawList: feathered antialiasing on thick lines, arcs and convex polygons at any zoom, plus an ImGui modal or the native `SDL_ShowSimpleMessageBox`. You write the camera transform yourself.
- **SFML 3.1** has no thick-line or arc primitives.
- **sokol** means building nearly everything yourself.
- **Godot 4.7** covers everything out of the box (`antialiased=true` drawing, `Camera2D`, `AcceptDialog`, `JSON`), but the project is editor-centric and uses GDScript rather than CMake/C++.
- **Rust** (macroquad or Bevy) costs the language; Bevy also changes its API before 1.0. Rust has the best parsing story (serde).
- **Odin + raylib** and **LÖVE** are workable but go against the C++ lean.
- Every C++ option adds nlohmann/json or toml++ via FetchContent.

Recommendation (for [02](02-choose-tech-stack.md) to decide): the front-runner is **C++ with raylib 6.2 plus rlImGui (or raygui)**. A close alternative is **C++ with SDL3 plus Dear ImGui with ImDrawList world rendering**; pick it if antialiasing quality at every zoom matters more than having a camera built in. Godot is the fallback if an engine is acceptable.

[findings](../research/tech-stack-options.md)
