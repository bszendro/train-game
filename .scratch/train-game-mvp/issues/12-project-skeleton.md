Type: grilling
Status: resolved
Label: wayfinder:grilling

# Project skeleton

## Question

What does the repository look like when building starts? Settle: the directory layout (core library, game executable, `core_tests`, `gamemaps/`, third-party fetches), target and executable names, the default window size (the window title is "Model Train", from [Screen flow](11-screen-flow.md)), how `gamemaps/default.json` gets next to the executable (copy step; macOS `.app` bundle with `Contents/Resources` or a plain executable for the MVP), the `default` preset on macOS and Windows (generator, compiler), and how the user checks host builds by hand since the agent can only run the `headless` build. Versions, presets, flags and the test setup are settled in [Agent verification environment](07-agent-verification-environment.md) and [Core library unit tests](10-core-unit-tests.md).

## Answer

Resolved 2026-12-15 (grilling). No ADR: everything here is cheap to change while the repo is small.

**Directory layout:**

```
CMakeLists.txt            top level: project, options, add_subdirectory
CMakePresets.json         headless + default (configure, build, test presets)
cmake/Dependencies.cmake  every FetchContent pin in one place (SDL, Dear ImGui, nlohmann/json, Catch2)
core/
  include/train/…         public headers, namespace `train`
  src/…
  tests/                  core_tests, the test catalog, the tolerance helpers
game/
  src/…                   main.cpp, screens, drawing, camera glue, script runner
gamemaps/
  default.json            the all-R2 Gleisplan outer loop
  test/                   r1-oval.json, outer-loop.json, broken-*.json
```

Third-party sources stay in FetchContent's `build/<preset>/_deps` and are never vendored. Dear ImGui has no CMake build of its own, so `Dependencies.cmake` defines an `imgui` static library from the fetched sources, with the SDL3 platform backend and the `SDL_Renderer` backend. `.gitignore`: `build/`, `testing-log/`.

**Targets:** `train_core` (static library, no SDL or ImGui), `core_tests` (links only `train_core` + Catch2), and `model_train` (the game: `model_train`, `model_train.exe`). The C++ namespace is `train`.

**Window:** title "Model Train" (one constant, shared with the menu title, see [Screen flow](11-screen-flow.md)). Default **1280×800 pt** (high pixel density on), resizable, opened centred. No fullscreen, and the size isn't remembered between runs. Scripted runs keep 800×600 ([Agent verification environment](07-agent-verification-environment.md)); `--window` overrides both.

**GameMap files next to the executable:** a plain executable on every platform, **no macOS `.app` bundle** for the MVP. A `POST_BUILD` `copy_directory` step copies `gamemaps/` into the executable's directory on every build, and `SDL_GetBasePath` finds it there. This amends the `.app/Contents/Resources` note in [Layout file format](05-layout-file-format.md). After editing a repo GameMap you rebuild, or point `--gamemap` at the repo file. A bundle (dock icon, app name) is for later, if the game is ever distributed.

**Presets:**
- `headless`: as in [Agent verification environment](07-agent-verification-environment.md) (Ninja, Debug, `SDL_UNIX_CONSOLE_BUILD=ON`, `build/headless/`), plus `TRAIN_WARNINGS_AS_ERRORS=ON`.
- `default` (macOS, Windows): Ninja, Debug, `build/default/`, the host's default compiler: AppleClang from the Xcode Command Line Tools on macOS, MSVC `cl` from a "Developer PowerShell for VS" on Windows. No Release preset and no Xcode or Visual Studio generator presets.
- `cmake_minimum_required` and the presets' `cmakeMinimumRequired` are **3.28**, so a slightly older Homebrew CMake works. The container has 4.5.1.
- Test presets `headless` and `default` as in [Core library unit tests](10-core-unit-tests.md).

**Warnings:** `-Wall -Wextra` (GCC/Clang) or `/W4` (MSVC) on our three targets only. The option `TRAIN_WARNINGS_AS_ERRORS` (default OFF) sets the `COMPILE_WARNING_AS_ERROR` target property on `train_core`, `core_tests` and `model_train`. Only the `headless` preset turns it on. Fetched dependencies are never built with warnings as errors (so no global `CMAKE_COMPILE_WARNING_AS_ERROR`). This way the agent can't leave warnings behind, and the user's host build is never blocked by a warning only AppleClang or MSVC reports. Such a warning gets reported and fixed in the next build session.

**Host check by the user:** the first build session writes `docs/host-build.md` (for the user, not agents):
- macOS prerequisites: `xcode-select --install`, `brew install cmake ninja`.
- Commands: `cmake --preset default`, `cmake --build --preset default`, `ctest --preset default`, then `build/default/model_train`.
- A one-minute smoke checklist: the menu appears; Start shows the layout with the train moving; scrolling works with arrows, WASD and the trackpad; Esc returns to the menu; `--gamemap gamemaps/test/broken-….json` shows the error popup; Quit and Cmd+Q exit.

Build sessions ask the user to run it on macOS at the end of each milestone. Windows is kept buildable but nobody checks it until someone has a Windows machine.
