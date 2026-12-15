# 05: Invalid GameMap shows the error popup

**What to build:** when the GameMap file can't be loaded, Start shows a "Can't load GameMap" popup over the menu with the file path and a message that names the problem. The player can only close it, which returns them to the menu. As settled in [Screen flow](../../train-game-mvp/issues/11-screen-flow.md) and [Layout file format](../../train-game-mvp/issues/05-layout-file-format.md).

**Blocked by:** 04 (A GameMap's track drawn on the game screen)

**Status:** resolved

- [x] Loader error cases, test-first with inline JSON and the test catalog; each checks that loading fails and that the message names the problem (item 8 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md), all except the train-start cases, which come in ticket 06): missing file, bad JSON, unknown `format`, `size` missing or malformed; unknown piece type, first piece without `at`, both `at` and `attach`, duplicate id, unknown id or joint in a reference, unresolvable default `to`, a joint connected twice
- [x] The popup: an ImGui modal titled "Can't load GameMap" showing the path, the message and an OK button; OK, Return or Esc close it and return to the menu with Start focused; the menu can't be used while the popup is open; closing the window still quits at once
- [x] Dump: `screen=error` and an `error=<message>` line while the popup is open
- [x] `gamemaps/test/broken-*.json`: a few deliberately broken files (e.g. bad JSON, unknown piece type, joint connected twice)
- [x] `testing-log/` records: `--gamemap` at a broken file → popup screenshot opened and checked, `screen=error` with the expected message; `key Return` → `screen=menu`

## Notes

- Added `loadGameMapFile(path, catalog)` in core so the "missing file" case is unit-testable; the app uses it. Message: `cannot read file '<path>'`.
- The "default `to` unresolvable" test uses a local one-joint `STOP` piece type added to a copy of the test catalog, since no shared test-catalog piece can leave a previous piece without a free joint.
- Loader now checks, with its own messages: top-level object, `format` present/integer, `size` shape and positive, `pieces` array, unknown piece type, duplicate id, `at` + `attach` together, first piece without `at`, unknown joint letter for the piece type.
- Popup keys are ignored on the frame it opens (the Return that pressed Start is still down then; the first attempt closed the popup at once).
- Not checked in the app: that the menu is unreachable under the popup (ImGui modal), and window close while the popup is open.
- Broken files: `gamemaps/test/broken-json.json`, `broken-piece-type.json`, `broken-joint-twice.json`.
- Testing record: testing-log/011-error-popup.md.
