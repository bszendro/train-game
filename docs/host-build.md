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
- [ ] Start shows the default layout (the whole of `Gleisplan.jpg`: two loops joined by a crossover at each end, with the station and siding tracks on the bottom side, 2950 x 1046 mm) with the red locomotive running clockwise on the outer loop at a steady speed, round the curves too. It opens on the top left; scroll down to see the sidings. Small jumps in the track at both ends of the outer loop's bottom straight and at the double slip are expected.
- [ ] Click the right outer drive box (grey box beside the outer switch at the right end): its knob moves and, on reaching that end, the train changes to the inner loop. To bring it back, click the left inner drive box.
- [ ] With the train on the inner loop (or on its way there), click the upper of the two boxes beside the three-way switch (bottom right): the train takes the siding above the inner loop and comes back to it through the two switches at the bottom left. A click on the lower box selects the other branch, towards the double slip; the same box again goes back to straight.
- [ ] The boxes of the other bottom switches click too, and their knobs move: the two switches at the bottom left, the switch on the diagonal above them, the switch on the lowest row and the double slip. The train only reaches the two dead-end sidings running anticlockwise, which this build has no way to do.
- [ ] A click on a drive box while the train is on that switch does nothing.
- [ ] Scrolling works: arrow keys and WASD, and the trackpad (two-finger scroll; Shift plus wheel scrolls sideways). The view stops at the edges of the layout, and you can reach all four sides of the loops.
- [ ] Resizing the window keeps the same spot at the centre of the view, and the view stays inside the layout.
- [ ] Esc returns to the menu; Esc on the menu does nothing.
- [ ] `build/default/model_train --gamemap gamemaps/test/broken-json.json`, then Start, shows the "Can't load GameMap" popup; OK returns to the menu.
- [ ] Quit and Cmd+Q exit, and so does closing the window.
- [ ] Any compiler warning during the build: tell the next build session.
