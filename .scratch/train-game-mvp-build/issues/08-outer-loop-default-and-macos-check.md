# 08: Gleisplan outer loop as the default GameMap, plus the MVP check on macOS

**What to build:** Start loads the real target layout, the outer loop of `Gleisplan.jpg` without switches (the all-R2 variant). It is wider than the window, so the player scrolls along it while the locomotive runs laps. The MVP is then checked end to end, headless by the agent and on macOS by the user.

**Blocked by:** 07 (Camera scrolling)

**Status:** resolved

- [x] `gamemaps/test/outer-loop.json` written from [Fleischmann Profi H0 track geometry](../../train-game-mvp/issues/03-profi-track-geometry.md): 2000 mm straights (10 × 6101) top and bottom, each end 6125, 6125, 6127, 6127, 6125, 6125, closed with `connections`; `size` [2950, 950] (55 mm from the centreline to every map edge, so the green margin is equal on all sides); train speed 300 mm/s
- [x] `gamemaps/default.json` becomes the outer loop; the R1 oval stays in `gamemaps/test/`
- [x] `testing-log/` records for a full headless pass: menu → Start → train running on the outer loop → scroll to both ends → Esc → menu → a broken GameMap shows the popup → Quit; screenshots opened and checked, including the train on a curve
- [x] `docs/host-build.md` smoke checklist is accurate for the finished MVP
- [x] The user is asked to run the `docs/host-build.md` smoke checklist on macOS; any warning or failure they report gets its own follow-up ticket

## Comments

macOS smoke check, run by the user: all items pass (menu, Start with the train running, scrolling, Esc to the menu, broken GameMap popup, Quit, Cmd+Q, closing the window, resizing). Problems found and fixed along the way:

- The menu and the game were drawn at half size in the top-left corner on Retina: the renderer scale was never set to the ImGui framebuffer scale (`656c471`, `testing-log/030`). Display diagnostics were added to the state dump (`1e003aa`).
- The loop touched the right edge of the map (`7857b6c`, `testing-log/031`); the map is now 2950 x 950 mm with equal green margins on all sides (`76074b6`, `testing-log/032`).
- GameMaps are now copied into the build folder on every build (`c68aa95`).

One cosmetic issue remains, deliberately not fixed: the contents are not redrawn while a window border is being dragged on macOS (SDL runs a modal loop there). It is cosmetic, always visible, and the fix (an event watch that renders from inside the modal loop) is risky.
