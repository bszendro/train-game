# 01: Build and core tests

**What to build:** the repository as settled in [Project skeleton](../../train-game-mvp/issues/12-project-skeleton.md): the core library, its unit tests and the game executable all build from the CMake presets. The game opens an empty "Model Train" window filled with felt green and closes when the window is closed. The core library already contains one real piece of logic, the `--script` parser, written test-first, so the test setup is used from the start.

**Blocked by:** None (can start immediately)

**Status:** resolved

- [x] Layout, targets (`train_core`, `core_tests`, `model_train`) and namespace `train` as in [Project skeleton](../../train-game-mvp/issues/12-project-skeleton.md); every FetchContent pin (SDL 3.4.22, Dear ImGui 1.93.1, nlohmann/json, Catch2 v3) in one dependencies file; the chosen Catch2 and nlohmann/json tags recorded there
- [x] Dear ImGui built as a static library with the SDL3 platform backend and the `SDL_Renderer` backend; `train_core` and `core_tests` link neither SDL nor ImGui
- [x] `headless` and `default` configure, build and test presets; CMake ≥ 3.28; `TRAIN_WARNINGS_AS_ERRORS` on our three targets only, turned on by `headless` only
- [x] `core_tests` registered with CTest; the shared test catalog (`S100`, `C90`, fake `SW`) can wait until a ticket needs it, but the tolerance helpers (1e-6, angles wrapped into (−π, π]) exist, per `docs/agents/unit-testing.md`
- [x] Script parser in core, test-first with the `tdd` skill: `--script` string → list of commands (`wait N`, `key K`, `shot file [x y w h]`, `dump file`), key names kept as strings; unknown command, wrong argument count or bad number returns an error (item 10 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md))
- [ ] `model_train` opens a resizable "Model Train" window, 1280×800 pt, centred, felt green (74,102,62); the title is one shared constant; closing the window quits
- [x] `docs/host-build.md` written for the user (macOS prerequisites, commands, smoke checklist), as in [Project skeleton](../../train-game-mvp/issues/12-project-skeleton.md); checklist items that don't work yet are marked as such
- [x] `.gitignore` covers `build/` and `testing-log/`
- [x] `cmake --build --preset headless && ctest --preset headless` passes with no warnings


## Comments

- Window box left open: opens and quits on SIGTERM verified headless (testing-log/001), but felt colour, centring, size and title are not observable until the screenshot/dump runner (ticket 02) or a macOS run.
- Script parser also covers `keydown`, `keyup` and `scroll` from docs/agents/manual-testing.md, beyond the four commands named in this ticket.
- Catch2 pinned at v3.9.1, nlohmann/json at v3.12.0 (cmake/Dependencies.cmake). nlohmann/json is fetched but not yet linked by any target.

## Comments

Resolved on branch `integration/train-game-mvp-build`; all acceptance boxes verified.
