# 08: Gleisplan outer loop as the default GameMap, plus the MVP check on macOS

**What to build:** Start loads the real target layout, the outer loop of `Gleisplan.jpg` without switches (the all-R2 variant). It is wider than the window, so the player scrolls along it while the locomotive runs laps. The MVP is then checked end to end, headless by the agent and on macOS by the user.

**Blocked by:** 07 (Camera scrolling)

**Status:** waiting-on-user (agent work done; only the macOS smoke check remains)

- [x] `gamemaps/test/outer-loop.json` written from [Fleischmann Profi H0 track geometry](../../train-game-mvp/issues/03-profi-track-geometry.md): 2000 mm straights (10 × 6101) top and bottom, each end 6125, 6125, 6127, 6127, 6125, 6125, closed with `connections`; `size` [2950, 950] (55 mm from the centreline to every map edge, so the green margin is equal on all sides); train speed 300 mm/s
- [x] `gamemaps/default.json` becomes the outer loop; the R1 oval stays in `gamemaps/test/`
- [x] `testing-log/` records for a full headless pass: menu → Start → train running on the outer loop → scroll to both ends → Esc → menu → a broken GameMap shows the popup → Quit; screenshots opened and checked, including the train on a curve
- [x] `docs/host-build.md` smoke checklist is accurate for the finished MVP
- [ ] The user is asked to run the `docs/host-build.md` smoke checklist on macOS; any warning or failure they report gets its own follow-up ticket
