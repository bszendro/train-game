# 07: The new default GameMap on the exact system

**What to build:** `gamemaps/default.json` becomes the spec's proposed default layout on the exact system: 75 pieces from one anchor (the inner loop's west curved switch, root at the origin), the six declared connections, and every connection exact. The current Fleischmann default moves to `gamemaps/` under another name, so it keeps loading. See [the spec](../spec.md#the-proposed-default-layout) and [drawings/layout.svg](../drawings/layout.svg). The prototype's `default_layout()` is the piece-by-piece reference.

**Blocked by:** 05, 06

**Status:** resolved

- [x] The map loads with no error, so every connection is exact; no open joints except the two buffer stops' dead ends
- [x] Same topology as today: two loops joined by a crossover at each end (the east one mirroring the west), rows a–e, the double slip, the three-way switch and two buffer-stopped sidings
- [x] Switch states and the train's start chosen so the locomotive runs round the outer loop, as today
- [x] Manual check per `docs/agents/manual-testing.md`, recorded in `testing-log/`: screenshots of the whole map and of both crossovers, the locomotive running through each crossover and the station rows, and the switch dump lines

## Answer

`gamemaps/default.json` is now the prototype's default layout on the exact system (75 pieces, anchor at (500, 200) mm so the map fits inside `size` [3000, 1100], six declared connections, all exact, only the two buffer-stop dead ends open). The two outer curved switches are in state 1 so the locomotive, started on the outer top row entering at B, runs clockwise round the outer loop through both crossovers. The old map is `gamemaps/fleischmann-default.json`. Shipped maps are covered by app checks only (`docs/agents/unit-testing.md` section 3), so there is no unit test that loads them: record `/workspace/testing-log/154-default-map.md` has the check (80 connections, the six declared ones exact, every joint connected, the track ending only at the two buffer stops). Manual check record: `/workspace/testing-log/153-default-map-exact.md`.
