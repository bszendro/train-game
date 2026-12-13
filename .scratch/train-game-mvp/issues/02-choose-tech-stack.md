Type: grilling
Status: resolved
Label: wayfinder:grilling
Blocked by: 01

# Choose the tech stack

## Question

Using the findings of [Tech stack options for a small native 2D game](01-tech-stack-options.md), which language, engine or libraries, and build system will the MVP use? Settle whether an engine pays for itself at this scope or whether a from-scratch build on a library wins. Record the choice as an ADR.

## Answer

Resolved 2026-12-08 (grilling). Recorded as [ADR 0001: C++20 on SDL3 + Dear ImGui, no game engine](../../../docs/adr/0001-cpp20-sdl3-imgui-no-engine.md).

- **No engine.** Libraries on C++/CMake; Godot rejected (editor formats, GDScript/C#; doesn't help with the hard part, the geometry).
- **SDL3 + Dear ImGui** over raylib: ImGui's `ImDrawList` draws the GameMap with feathered AA at any zoom; the camera (world mm → screen px) is ~20 lines of our own.
- **Render backend:** `imgui_impl_sdlrenderer3`; ImGui built with 32-bit draw indices.
- **Error on invalid layout:** an ImGui modal popup (not a native OS dialog).
- **C++20.**
- **Dependencies:** CMake FetchContent pinned to release tags (SDL3, Dear ImGui, the file parser chosen in [Layout file format](05-layout-file-format.md)).
- **Two targets:** a core library (piece types, layout, geometry, validation, train movement; no SDL/ImGui) and the game executable (window, camera, drawing, menu, input).
- **Platforms:** the user's host is **macOS** (primary manual check). The agent works in a Linux Docker container; Windows is kept buildable. No CI (no remote).
- **Surfaced:** the agent needs a way to run the app in the container and check screenshots → new ticket [Agent verification environment](07-agent-verification-environment.md).
