# 04: A GameMap's track drawn on the game screen (R1 oval)

**What to build:** Start loads a GameMap file and the game screen shows its layout of straight and curved pieces, drawn in the "Model" style. The first GameMap is a minimal R1 oval, which is also the default GameMap until ticket 08. There is no train and no scrolling yet: the view shows the centre of the GameMap.

**Blocked by:** 03 (Menu and screen flow)

**Status:** ready-for-agent

Decisions: [Layout representation model](../../train-game-mvp/issues/04-layout-representation.md) (+ ADR 0002), [Layout file format](../../train-game-mvp/issues/05-layout-file-format.md), [Train movement model](../../train-game-mvp/issues/06-train-movement-model.md) (piece type shape), [Track and locomotive rendering](../../train-game-mvp/issues/09-track-rendering.md), [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md).

- [ ] Core, test-first: piece types as joints (stored, not derived) + `paths` keyed (entry, exit) with line or arc geometry (arc = centre, radius, start angle, signed sweep; every path's reverse also a path) + per-state `route: entry → exit | null` (a named dead-end constant); world units mm, y up, radians CCW
- [ ] Core, test-first: the catalog is passed in; the shared test catalog (`S100`, `C90`, fake `SW`) lives in one test helper file
- [ ] Core, test-first: placed pieces with absolute pose, state and one connection slot per joint; placing by `at` and `attach` (defaults: my joint A → the previous piece's first free joint in letter order, evaluated before `connections`); every connection mutual (items 1 and 2 of [Core library unit tests](../../train-game-mvp/issues/10-core-unit-tests.md), closure included)
- [ ] Core, test-first: the loader reads JSON with comments (nlohmann/json, `ignore_comments`): `format` 1, `size`, `pieces` (`type`, optional `id`, `state` default 0, `at` in degrees or `attach`), optional `connections`; one success test (poses, connections, defaults). The `train` object may be present and is ignored until ticket 06. Error cases come in ticket 05
- [ ] The built-in Fleischmann catalog: 6101, 6102, 6103, 6120, 6122, 6125, 6127, using the values in [Fleischmann Profi H0 track geometry](../../train-game-mvp/issues/03-profi-track-geometry.md); every curved piece turns left from A to B. Not unit-tested against these values
- [ ] `gamemaps/test/r1-oval.json` (minimal closed R1 oval, with a `train` block for later) and `gamemaps/default.json` (the same oval for now); `gamemaps/` copied beside the executable after every build and found with `SDL_GetBasePath`; `--gamemap <path>` overrides the file
- [ ] Track drawn in style A "Model": ballast 40 mm, sleepers 30×3 mm evenly spaced per path (n = max(1, ⌊length / 7.5⌋)), rails 1 mm at ±8.25 mm, a rail joiner on each rail drawn once per connected joint pair, arcs by `PathArcTo` with ImGui's max-error tessellation, strokes at least 1 px; colours and draw order as in the rendering decision; 1 mm = 1 pt, screen y flipped
- [ ] Start → the game screen shows the oval centred; Esc → menu; the next Start reloads the file from disk
- [ ] Unit tests pass; `testing-log/` record: a screenshot of the R1 oval, opened and checked (closed loop, even sleepers, joiners at the joints, smooth arcs)
