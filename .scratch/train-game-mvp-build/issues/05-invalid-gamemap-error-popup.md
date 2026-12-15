# 05: Invalid GameMap shows the error popup

**What to build:** when the GameMap file can't be loaded, Start shows a "Can't load GameMap" popup over the menu with the file path and a message that names the problem. The player can only close it, which returns them to the menu. As settled in [Screen flow](../../train-game-mvp/issues/11-screen-flow.md) and [Layout file format](../../train-game-mvp/issues/05-layout-file-format.md).

**Blocked by:** 04 (A GameMap's track drawn on the game screen)

**Status:** ready-for-agent (window-close check outstanding)

- [x] Loader error cases, test-first with inline JSON and the test catalog; each checks that loading fails and that the message names the problem (item 8 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md), all except the train-start cases, which come in ticket 06): missing file, bad JSON, unknown `format`, `size` missing or malformed; unknown piece type, first piece without `at`, both `at` and `attach`, duplicate id, unknown id or joint in a reference, unresolvable default `to`, a joint connected twice
- [x] The popup: an ImGui modal titled "Can't load GameMap" showing the path, the message and an OK button; OK, Return or Esc close it and return to the menu with Start focused; the menu can't be used while the popup is open
- [ ] Closing the window while the popup is open still quits at once (the quit-event path is checked, the window's close button is not: see Notes)
- [x] Dump: `screen=error` and an `error=<message>` line while the popup is open
- [x] `gamemaps/test/broken-*.json`: a few deliberately broken files (e.g. bad JSON, unknown piece type, joint connected twice)
- [x] `testing-log/` records: `--gamemap` at a broken file → popup screenshot opened and checked, `screen=error` with the expected message; `key Return` → `screen=menu`

## Notes

- Added `loadGameMapFile(path, catalog)` in core so the "missing file" case is unit-testable; the app uses it. Message: `cannot read file '<path>'`.
- The "default `to` unresolvable" test uses a local one-joint `STOP` piece type added to a copy of the test catalog, since no shared test-catalog piece can leave a previous piece without a free joint.
- Loader now checks, with its own messages: top-level object, `format` present/integer, `size` shape and positive, `pieces` array, unknown piece type, duplicate id, `at` + `attach` together, first piece without `at`, unknown joint letter for the piece type.
- Popup keys are ignored on the frame it opens (the Return that pressed Start is still down then; the first attempt closed the popup at once).
- Review fixes: `attach.joint` is validated against the piece type (message `unknown joint 'Z' of 'S100'`); error messages are collapsed to one line in the loader (names from the file may hold newlines) and again in the dump; a directory path reports `cannot read file`; the `openErrorPopup` flag is gone (the popup opens when `!IsPopupOpen`); `screenName(Screen)` replaces the nested ternary.
- Menu behind the popup: checked in the app (record 012): Down/Up/Tab/Left/Right leave the popup open and the menu unhighlighted; Return closes it and the next Return reopens it (Start focused, Quit not activated).
- Window close: checked only as an SDL quit event (SIGTERM while the popup is open exits 0 in about 30 ms, record 012). The window's own close button can't be pressed offscreen and the script has no quit command, so that box stays unticked.
- Broken files: `gamemaps/test/broken-json.json`, `broken-piece-type.json`, `broken-joint-twice.json`.
- Testing records: testing-log/011-error-popup.md, 012-error-popup-recheck.md (recheck of 011).
