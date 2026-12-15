# 03: Menu and screen flow

**What to build:** the player sees the centred "Model Train" menu and can choose Start or Quit with the keyboard or the mouse. Start opens a game screen, still empty (just felt green), and Esc returns to the menu. As settled in [Screen flow](../../train-game-mvp/issues/11-screen-flow.md).

**Blocked by:** 02 (Scripted headless runs with screenshots)

**Status:** ready-for-agent

- [ ] Menu: one ImGui window centred on the screen, no title bar, not movable or resizable, auto-sized; a large "Model Train" title line (the shared title constant), then Start and Quit stacked as buttons of equal width; felt-green background
- [ ] ImGui keyboard navigation on; Start is focused whenever the menu opens; Up/Down move, Return/Space press; the mouse works too
- [ ] Start → game screen (empty for now); Quit exits
- [ ] Esc on the game screen → menu with Start focused; Esc on the menu does nothing
- [ ] SDL's quit event (window close, Cmd+Q, Alt+F4) quits straight away from any screen
- [ ] Script command `key K` injects a real key press and release (`SDL_PushEvent`, SDL key names); the dump reports `screen=menu` or `screen=game`
- [ ] `testing-log/` records: menu screenshot looks right; `key Return` → `screen=game`; `key Escape` → `screen=menu`; Esc on the menu stays on the menu; Down + Return quits with exit code 0 before the script ends
