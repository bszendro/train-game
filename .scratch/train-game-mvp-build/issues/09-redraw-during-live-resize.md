# 09: Redraw while the window border is being dragged (macOS)

**What to build:** while the user drags a window border on macOS, the contents are redrawn at the new size, not shown shrunk or stretched until the border is released.

**Blocked by:** none

**Status:** ready-for-agent

Found in the macOS smoke check of [08](08-outer-loop-default-and-macos-check.md). Cosmetic; resizing itself works and the view is correct once the border is released.

**Cause:** macOS runs a modal event loop while a border is dragged, so `SDL_PollEvent` and our main loop stop until release.

**Approach:** register `SDL_AddEventWatch` for `SDL_EVENT_WINDOW_EXPOSED` and the resize events (SDL calls it from inside the modal loop, on the main thread on macOS), and draw a frame from it.

- [ ] The render part of the main loop (clear, ImGui frame, menu or track and locomotive, present) is one function, called from the loop and from the event watch
- [ ] The watch only renders: it doesn't advance the simulation, read the script runner or consume events, so the train just pauses during the drag
- [ ] The watch renders only on the main thread
- [ ] Headless: scripted runs and screenshots are unchanged (compare a `testing-log/` shot before and after)
- [ ] The user checks on macOS that dragging a border keeps the contents at the right size, on the menu and on the game screen
