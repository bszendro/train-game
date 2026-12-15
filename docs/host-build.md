# Building on your Mac

For you, not for agents. The agent only builds the `headless` preset in its container; this page is how you check the real macOS build.

## Prerequisites

```
xcode-select --install
brew install cmake ninja
```

CMake 3.28 or newer is needed.

## Build and run

```
cmake --preset default
cmake --build --preset default
ctest --preset default
build/default/model_train
```

The first configure downloads SDL, Dear ImGui, nlohmann/json and Catch2 (needs network). The `default` preset does not turn warnings into errors; if AppleClang reports a warning, tell the next build session.

## One-minute smoke checklist

- [ ] A resizable "Model Train" window opens centred, felt green, about 1280x800 pt.
- [ ] The menu shows the title with Start and Quit (Up/Down and Return, or the mouse).
- [ ] Start shows the default layout (a wide oval, 2950 x 950 mm) with the red locomotive running laps at a steady speed, round the curves too.
- [ ] Scrolling works: arrow keys and WASD, and the trackpad (two-finger scroll; Shift plus wheel scrolls sideways). The view stops at the edges of the layout, and you can reach all four sides of the loop.
- [ ] Resizing the window keeps the same spot at the centre of the view, and the view stays inside the layout.
- [ ] Esc returns to the menu; Esc on the menu does nothing.
- [ ] `build/default/model_train --gamemap gamemaps/test/broken-json.json`, then Start, shows the "Can't load GameMap" popup; OK returns to the menu.
- [ ] Quit and Cmd+Q exit, and so does closing the window.
- [ ] Any compiler warning during the build: tell the next build session.
