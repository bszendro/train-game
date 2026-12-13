# C++20 on SDL3 + Dear ImGui, no game engine

The game is C++20 built with CMake, on SDL3 (window, input, `SDL_Renderer`) and Dear ImGui, which draws both the UI and the GameMap itself through `ImDrawList` (feathered antialiasing, no MSAA). We chose libraries over an engine because the hard part of this game is track geometry and train movement, which no engine provides, while the parts an engine would give (camera, shapes, dialogs) are cheap here.

## Considered Options

- **Godot 4.7**: covers drawing, camera and UI out of the box, but moves the project into editor formats and GDScript/C#, away from C++/CMake.
- **raylib 6.2**: least setup and a built-in `Camera2D`, but antialiasing only via MSAA, which risks shimmering on thin sleepers when zoomed out. Its saving (the camera) is about 20 lines.
- SFML, sokol, Rust (macroquad/Bevy), Odin, LÖVE: see [tech stack research](../../.scratch/train-game-mvp/research/tech-stack-options.md).

## Consequences

- The camera (world millimetres → screen pixels) is our own code.
- ImGui is built with 32-bit draw indices (`ImDrawIdx = unsigned int`), since a large layout can exceed 65,536 vertices in one draw list.
- Rendering backend is `imgui_impl_sdlrenderer3`; SDL picks Direct3D/Metal/Vulkan/OpenGL per platform.
- Domain code (piece types, layout, geometry, validation, train movement) lives in a core library with no SDL/ImGui dependency.
