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

Items marked (not yet) do not work yet.

- [ ] A resizable "Model Train" window opens centred, felt green, about 1280x800 pt. Closing it quits.
- [ ] The menu appears (not yet)
- [ ] Start shows the layout with the train moving (not yet)
- [ ] Scrolling works with arrows, WASD and the trackpad (not yet)
- [ ] Esc returns to the menu (not yet)
- [ ] `--gamemap gamemaps/test/broken-....json` shows the error popup (not yet)
- [ ] Quit and Cmd+Q exit (not yet; closing the window works)
