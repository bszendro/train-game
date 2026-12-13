# Research: tech stack options for the MVP

Ticket: [01 Tech stack options](../issues/01-tech-stack-options.md). Researched 2026-12-08.
This file is input to [02 Choose the tech stack](../issues/02-choose-tech-stack.md). It does not make the decision.

## What the MVP needs from a stack

Taken from [map.md](../map.md):

- Native builds for Windows, Linux and macOS. No web tech.
- Procedural, antialiased 2D drawing on the **GameMap**: rails as thick lines and arcs, sleepers as ticks, and **Locomotive** and **Wagon** bodies as *rotated* rounded rectangles. Each vehicle is positioned by two bogie points, so it sits at an arbitrary angle.
- World units are millimetres. A 2D camera has to pan, and zoom if that is cheap.
- A Start/Quit menu, plus a modal error box for an invalid **Layout** file.
- A parser for one hand-edited text file (JSON, TOML or YAML).
- The user knows C++ well and leans towards C++, CMake and Dear ImGui.

## Versions checked (GitHub / crates.io APIs, 2026-12-08)

| Project | Latest release | Date | Licence |
|---|---|---|---|
| raylib | 6.2 | 2026-10-15 | Zlib |
| raygui | 5.0 | 2026-07-20 | Zlib |
| rlImGui (raylib-extras) | no releases; last push 2026-11-09 | | Zlib |
| SDL | 3.4.22 | 2026-12-01 | Zlib |
| Dear ImGui | v1.93.1 | 2026-11-26 | MIT |
| SFML | 3.1.0 | 2026-04-16 | Zlib |
| ImGui-SFML | v3.0 | 2025-01-03 | MIT |
| sokol | no tagged releases; master pushed 2026-12-07 | | Zlib |
| macroquad | 0.4.16 (crates.io) | 2026-07-30 | MIT/Apache-2.0 |
| Bevy | v0.20.1 | 2026-10-28 | MIT/Apache-2.0 |
| bevy_prototype_lyon / bevy_egui | 0.18.0 / 0.43.1 | 2026-11 / 2026-10 | MIT/Apache-2.0 |
| Godot | 4.7.2-stable | 2026-08-18 | MIT |
| LÖVE | 11.5 (main branch already says 12.0, unreleased) | 2023-12-03 | Zlib |
| Odin | dev-2026-12 (monthly tags) | 2026-12-01 | Zlib |
| nlohmann/json | v3.12.0 | 2025-04-11 | MIT |
| toml++ | v3.5.1 | 2026-11-22 | MIT |

Sources: `api.github.com/repos/<owner>/<repo>/releases/latest` and `crates.io/api/v1/crates/<name>`.

## Options

### 1. C++ with raylib 6.2 (+ raygui or rlImGui)

- **Build:** CMake with FetchContent. The official example is [`projects/CMake/CMakeLists.txt`](https://github.com/raysan5/raylib/blob/6.2/projects/CMake/CMakeLists.txt) ("FetchContent is available in 3.11+"). The dependencies (GLFW and others) are vendored, so the same build works on all three platforms. Effort: low.
- **Vector drawing** ([raylib.h @6.2](https://github.com/raysan5/raylib/blob/6.2/src/raylib.h)):
  - Thick lines: `DrawLineEx(start, end, thick, color)`.
  - Arcs: `DrawRing(center, inner, outer, startAngle, endAngle, segments, color)` draws a thick arc. That maps directly onto a curved rail with a given gauge width.
  - Curves: `DrawSpline*` and `DrawSplineSegmentBezierCubic` take a thickness.
  - Rounded rectangles: `DrawRectangleRounded(rec, roundness, segments, color)` cannot rotate. `DrawRectanglePro` can rotate but has no rounding. For a rotated rounded rectangle you need `rlPushMatrix/rlTranslatef/rlRotatef` from rlgl around the call, or your own polygon through `DrawTriangleFan`.
  - Antialiasing: shapes are plain triangles. Smooth edges come only from MSAA via `SetConfigFlags(FLAG_MSAA_4X_HINT)` ("try enabling MSAA 4X").
- **Camera:** built in. `Camera2D {offset, target, rotation, zoom}`, `BeginMode2D`, and `GetScreenToWorld2D` cover pan and zoom directly.
- **UI:** raygui 5.0 has `GuiButton`, `GuiWindowBox` and `GuiMessageBox(bounds, title, message, buttons, …)`, which is enough for the menu and the error box. If you want Dear ImGui, rlImGui provides a raylib backend; it is small and community-maintained.
- **Text file:** none included, so add nlohmann/json or toml++ via FetchContent.
- **Maturity/docs:** about 36k stars, active (pushed 2026-12-07). The docs are a cheatsheet plus many examples rather than a reference manual. It is a C API, so a C++ developer can pick it up in a day.

### 2. C++ with SDL3 + Dear ImGui

- **Build:** SDL [README-cmake](https://github.com/libsdl-org/SDL/blob/release-3.4.22/docs/README-cmake.md) supports `add_subdirectory` or FetchContent. Dear ImGui ships no CMakeLists, so you list its `.cpp` files and the `imgui_impl_sdl3` and `imgui_impl_sdlrenderer3` (or `sdlgpu3`) backends yourself. Effort: low to medium.
- **Vector drawing:**
  - SDL_Renderer ([SDL_render.h](https://github.com/libsdl-org/SDL/blob/release-3.4.22/include/SDL3/SDL_render.h)) offers `SDL_RenderLine/Lines`, which draw 1-pixel lines, and `SDL_RenderGeometry` for arbitrary triangles. It has no thick-line, arc, rounded-rectangle or antialiasing helpers.
  - The practical route is to draw the world with ImGui's **ImDrawList** on the background draw list ([imgui.h @v1.93.1](https://github.com/ocornut/imgui/blob/v1.93.1/imgui.h)). It has `AddLine(p1, p2, col, thickness)`, `PathArcTo` + `PathStroke` for thick arcs, `AddBezierCubic(…, thickness)`, `AddConvexPolyFilled` (feed it the four rotated corners plus corner arcs to get a rotated rounded rectangle), and `AddRectFilled(…, rounding)` for axis-aligned ones.
  - ImDrawList antialiases with feathered edges (`ImDrawListFlags_AntiAliasedLines/Fill`), so you do not need MSAA. Edges stay crisp at every zoom level because you transform to screen space before you submit the shapes.
- **Camera:** none built in. You write a world→screen transform (a scale plus an offset), which is about 20 lines. `SDL_SetRenderScale` exists, but it would also scale the UI.
- **UI:** `ImGui::Button`, `OpenPopup` and `BeginPopupModal` cover the menu and the modal. SDL3 also has a native OS dialog, `SDL_ShowSimpleMessageBox(flags, title, message, window)` ([SDL_messagebox.h](https://github.com/libsdl-org/SDL/blob/release-3.4.22/include/SDL3/SDL_messagebox.h)), which is a real modal box the player can only close.
- **Text file:** add nlohmann/json or toml++.
- **Maturity/docs:** SDL is the industry-standard platform layer (17k stars, very active, thorough wiki). Dear ImGui is the most widely used immediate-mode UI (77k stars). This is the user's own preferred stack, so the learning cost is close to zero. The cost is more plumbing: your own camera and your own shape helpers.

### 3. C++ with SFML 3.1

- **Build:** the official [cmake-sfml-project](https://github.com/SFML/cmake-sfml-project/blob/master/CMakeLists.txt) template uses FetchContent with `GIT_TAG 3.1.0`. On Linux you install the system dev packages first. Effort: low.
- **Vector drawing:** `sf::RectangleShape`, `sf::CircleShape` and `sf::ConvexShape` (see `include/SFML/Graphics` @3.1.0). There is no thick-line primitive, so you use a rotated rectangle. There is no arc primitive and no rounded rectangle, so you build both as `ConvexShape` points or a `VertexArray`. Every shape takes a transform, so rotation is free. Antialiasing is MSAA only, through `ContextSettings::antiAliasingLevel`.
- **Camera:** `sf::View` (setCenter, zoom, mapPixelToCoords) is good.
- **UI:** nothing built in for widgets. Use ImGui-SFML (v3.0, January 2025, targets SFML 3).
- **Text file:** add a library.
- **Maturity/docs:** mature, with good tutorials and modern C++17 idioms in 3.x. The 3.1 highlights are text shaping (HarfBuzz) and networking, which this MVP does not use ([release notes](https://github.com/SFML/SFML/releases/tag/3.1.0)). You would write more shape code than with raylib.

### 4. C/C++ with sokol

- **Build:** header-only files dropped into a CMake target. You have to pick a graphics backend per platform (D3D11, Metal or GL) and handle shader cross-compilation with `sokol-shdc` if you write custom shaders. Effort: medium.
- **Vector drawing:** the core has none. `sokol_gl.h` is an OpenGL-1.x-style immediate API (lines and triangles). The third-party [sokol_gp](https://github.com/edubart/sokol_gp) adds 2D shapes but no thick-line, arc or rounded-rectangle helpers. Antialiasing is MSAA through the `sample_count` setting. Another option is to render the world with ImDrawList through `sokol_imgui.h`, as in option 2.
- **Camera:** you write it (matrices in sokol_gl or sokol_gp).
- **UI:** `sokol_imgui.h` or `sokol_nuklear.h` ([README](https://github.com/floooh/sokol)).
- **Maturity:** solid and active (about 10k stars), but there are no tagged releases, and the documentation lives in the header comments. The design targets minimal binaries and WASM, which this project does not need. It adds the most plumbing of any option with no gain for this MVP.

### 5. Rust with macroquad 0.4.16

- **Build:** `cargo run` works on all three platforms with no system dependencies. Effort: very low once Rust is installed.
- **Vector drawing** ([shapes.rs](https://github.com/not-fl3/macroquad/blob/master/src/shapes.rs)): `draw_line(…, thickness)`, `draw_arc`, and `draw_rectangle_ex` with a `rotation` parameter. There is no rounded rectangle, so you build one from a polygon. Antialiasing is MSAA through `Conf.sample_count`, which defaults to 1.
- **Camera:** `Camera2D { zoom, target, … }` with `screen_to_world`.
- **UI:** the built-in `macroquad::ui` is basic but enough for buttons and a window.
- **Text file:** serde with `serde_json` (1.0.157) or `toml` (1.2.3, TOML 1.1). This is the best text-file story of any option, because you get typed deserialization with good error messages.
- **Maturity:** a single main maintainer, about 4.8k stars, and the 0.4 line has been unchanged for years (last push 2026-08). The cost is learning Rust, which takes a C++ developer weeks before they are productive.

### 6. Rust with Bevy 0.20.1

- **Build:** cargo. The first compile is heavy (hundreds of crates), and on Linux you need the ALSA/udev dev packages.
- **Drawing:** Gizmos give immediate-mode `arc_2d`, `rounded_rect_2d` and lines, with a configurable `line.width` ([bevy_gizmos @v0.20.1](https://github.com/bevyengine/bevy/tree/v0.20.1/crates/bevy_gizmos/src)). Filled, tessellated shapes come from bevy_prototype_lyon 0.18. MSAA is on by default (`Msaa::Sample4` is `#[default]`).
- **Camera:** a `Camera2d` entity with an orthographic projection scale.
- **UI:** bevy_ui plus the newer bevy_feathers widgets, or bevy_egui.
- **Text file:** serde, or Bevy's asset loaders.
- **Maturity:** about 50k stars and very active, but still before 1.0, with breaking changes in every minor release. You have to learn both Rust and ECS. That is the steepest learning curve of all the options, and the engine is far larger than the MVP needs.

### 7. Godot 4.7 (GDScript or C#)

- **Build:** download the editor. You export with official export templates for Windows, Linux and macOS. Signing and notarizing a macOS build in practice needs a Mac. C# needs the .NET SDK and the .NET build of the editor. Effort: very low, but the project lives in the editor's scene and resource formats, not in CMake.
- **Drawing** ([CanvasItem docs, 4.7](https://docs.godotengine.org/en/stable/classes/class_canvasitem.html)):
  - `draw_line`, `draw_polyline` and `draw_arc` all take `width` and `antialiased: bool`. Antialiasing works through feathered edges for any positive width.
  - Rotation comes from `draw_set_transform(position, rotation, scale)` or a node transform. A rotated rounded rectangle is `draw_style_box` with a `StyleBoxFlat` that has corner radii, under a transform.
  - Built-in `Line2D` and `Polygon2D` nodes also exist.
- **Camera:** the `Camera2D` node has `zoom`, smoothing and limits (for clamping to the GameMap bounds).
- **UI:** `Control` nodes (`Button`, `VBoxContainer`) and `AcceptDialog` for the error modal. This is the most complete UI of any option.
- **Text file:** the built-in `JSON` class (`JSON.parse` with an error line and message) and `ConfigFile` (INI-like). It has no TOML or YAML.
- **Maturity:** about 122k stars, MIT licence, the best documentation of any option, and a big community. A C++ developer needs a few days to learn the editor, scenes and nodes, and GDScript. C++ is only possible through GDExtension, which works against the engine's grain.

### 8. Others that stand out

- **Odin + raylib:** Odin ships `vendor:raylib` (binding `VERSION :: "6.2"`), `vendor:microui`, `vendor:sdl3` and `vendor:nanovg`, plus `core:encoding/json` and `core:encoding/ini` in the standard library ([Odin repo @dev-2026-12](https://github.com/odin-lang/Odin/tree/dev-2026-12/vendor)). There is no package manager to set up. You get raylib's feature set (option 1) with a nicer language. The costs are a new language, monthly dev tags rather than stable releases, and a smaller ecosystem.
- **LÖVE 11.5 (Lua):** `love.graphics.line` with `setLineWidth` and `setLineJoin`, `arc`, and `rectangle` with optional `rx, ry` corner radii. Rotation comes from `push/translate/rotate/scale`. The window has an `msaa` setting. `love.window.showMessageBox` opens a native modal. All of these were checked in the [11.5 source](https://github.com/love2d/love/blob/11.5/src/modules/graphics/wrap_Graphics.cpp). There are no widgets, and JSON needs a pure-Lua library. The last stable release is from December 2023; 12.0 is unreleased, and the main branch already reports "12.0". It is quick to start but has no static types and goes against the C++ preference.
- **NanoVG** (C, for vector drawing): its API is shaped like canvas, with true antialiased strokes, arcs and rounded rectangles under transforms. It would be a good fit, but I did not check its maintenance status for this note (Odin carries a vendor copy). It is mentioned only as a possible drawing layer on top of SDL3 or GLFW.

## Comparison

Scores run from ++ (comes free) through + (easy), ~ (a little DIY) and − (DIY or awkward) to −− (heavy). "Learn" means the learning cost for someone fluent in C++.

| Stack | Build ×3 | AA thick lines / arcs | Rotated rounded rect | Camera pan/zoom | Menu + modal | Text file | Maturity/licence | Learn |
|---|---|---|---|---|---|---|---|---|
| C++ raylib 6.2 (+raygui/rlImGui) | ++ FetchContent | + `DrawLineEx`, `DrawRing`; AA only via MSAA | ~ rlgl matrix push | ++ `Camera2D` | + raygui `GuiMessageBox` / ImGui | ~ add nlohmann/toml++ | ++ Zlib, active | ++ |
| C++ SDL3 + Dear ImGui | + (ImGui files by hand) | ++ ImDrawList, feathered AA | + `AddConvexPolyFilled` | ~ own transform | ++ ImGui modal or native `SDL_ShowSimpleMessageBox` | ~ add lib | ++ Zlib/MIT | ++ (preferred stack) |
| C++ SFML 3.1 (+ImGui-SFML) | + FetchContent, Linux deps | − no thick line/arc; MSAA | ~ ConvexShape + transform | ++ `sf::View` | + via ImGui-SFML | ~ add lib | + Zlib | + |
| C/C++ sokol | − backend + shdc | − DIY (or ImDrawList) | − DIY | − DIY | + sokol_imgui | ~ add lib | + Zlib, no releases | ~ |
| Rust macroquad 0.4 | ++ cargo | + line/arc; MSAA opt-in | ~ polygon | + `Camera2D` | ~ basic ui | ++ serde | ~ single maintainer | − Rust |
| Rust Bevy 0.20 | + cargo, heavy | + gizmos/lyon, MSAA default | + `rounded_rect_2d` | + | + bevy_ui/egui | ++ serde | ~ pre-1.0 churn | −− Rust + ECS |
| Godot 4.7 | ++ editor export | ++ `antialiased=true` | ++ StyleBoxFlat + transform | ++ `Camera2D` | ++ `AcceptDialog` | + JSON only | ++ MIT, huge | ~ editor + GDScript |
| Odin + raylib | + `odin build` | as raylib | as raylib | ++ | + raygui/microui | + core json | ~ dev tags | ~ new language |
| LÖVE 11.5 | + runtime + .love | + line/arc, MSAA | + rx/ry + rotate | + push/scale | ~ native box, no widgets | − Lua lib | ~ stale stable | ~ Lua, untyped |

## Recommendation (input to ticket 02)

- **Front-runner: C++ with raylib 6.2 plus Dear ImGui through rlImGui** (or raygui if one less dependency matters more), with nlohmann/json or toml++. It needs the least setup across three platforms with CMake, and it has a built-in `Camera2D`. `DrawRing` and `DrawLineEx` match rails and curves one to one, and MSAA 4x is one flag. The only awkward part is the rotated rounded rectangle, which needs a few rlgl lines or a small polygon helper.
- **Close alternative: C++ with SDL3 plus Dear ImGui, drawing the world with ImDrawList.** This is exactly the user's preferred stack. It gives the best line quality at any zoom (feathered antialiasing, no MSAA) and a native OS message box for free. You pay with a hand-written camera transform and listing the ImGui sources in CMake.
- **If an engine is acceptable: Godot 4.7.** It covers every requirement out of the box, with the best antialiased drawing, camera and UI. You trade that for editor-centric projects, GDScript, and leaving CMake/C++ behind.
- **Not recommended for this MVP:**
  - SFML: it lacks thick lines and arcs.
  - sokol: too much plumbing.
  - Rust (macroquad or Bevy): the language cost, plus Bevy's churn.
  - Odin and LÖVE: workable, but they go against the C++ lean with no gain that matters here.

## Open points for ticket 02

- Is MSAA 4x good enough at high zoom-out, where many thin sleepers alias? If not, that argues for ImDrawList-style feathered antialiasing (SDL3 + ImGui) or Godot.
- JSON or TOML for the layout file is ticket 05's decision. Every C++ option can use either library, and both install with FetchContent.
