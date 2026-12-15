Type: grilling
Status: resolved
Label: wayfinder:grilling

# Screen flow

## Question

What screens does the MVP have and how does the player move between them? Settle: the menu's look and layout (ImGui window or custom, title text, Start/Quit buttons, keyboard navigation with Return/arrows), what Start does (load the GameMap; on failure the error modal from [Layout file format](05-layout-file-format.md) over the menu, closeable only), whether the game screen keeps or discards its state on Esc (does Start after Esc reload the file and restart the train?), whether Esc on the menu quits or does nothing, window close (title-bar ×, Cmd+Q on macOS) from any screen, and what the state dump's `screen` field reports for each (see [Agent verification environment](07-agent-verification-environment.md)).

## Answer

Resolved 2026-12-15 (grilling).

**Screens:** two, **menu** and **game**. A load error is an ImGui modal popup over the menu, not a screen of its own.

**Menu look:** one ImGui window centred on the screen: no title bar, not movable or resizable, auto-sized. Inside it, a large title line **"Model Train"** (working title, one constant; also the window title, see [Project skeleton](12-project-skeleton.md)), then **Start** and **Quit** stacked as buttons of equal width. Background: plain felt green as in the game ([Track and locomotive rendering](09-track-rendering.md)); no layout drawn behind the menu.

**Menu input:** ImGui keyboard navigation on; **Start** is focused whenever the menu opens. Up/Down move between the buttons, Return/Space press one; the mouse works too. No W/S on the menu. (GameMap panning keeps arrow keys *and* WASD, as in [Camera controls](08-camera-controls.md).)

**Start:** loads the GameMap file synchronously (no loading screen).
- Success: straight to the game screen; the camera centres on the locomotive and the train starts moving.
- Failure: the error modal over the menu, titled "Can't load GameMap", showing the file path, the error message and an **OK** button. OK, Return or Esc close it, back to the menu with Start focused. While it's open the menu can't be used.

**Esc:**
- On the game screen: back to the menu, and the game state is **discarded**. The next Start reloads the file from disk and restarts the train from its start position (edit the JSON → Esc → Start to see changes). No "Continue".
- On the menu: does nothing (so a double Esc from the game can't quit).

**Window close:** SDL's quit event (title-bar ×, Cmd+Q on macOS, Alt+F4 on Windows) quits straight away from any screen or popup, without asking, the same as the Quit button. Nothing to save.

**Game screen:** only the world is drawn; no hint text, no speed readout.

**State dump:** `screen=menu`, `screen=game`, or `screen=error` while the modal is open, with an extra `error=<message>` line.
