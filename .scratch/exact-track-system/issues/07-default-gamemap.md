# 07: The new default GameMap on the exact system

**What to build:** `gamemaps/default.json` becomes the spec's proposed default layout on the exact system: 75 pieces from one anchor (the inner loop's west curved switch, root at the origin), the six declared connections, and every connection exact. The current Fleischmann default moves to `gamemaps/` under another name, so it keeps loading. See [the spec](../spec.md#the-proposed-default-layout) and [drawings/layout.svg](../drawings/layout.svg). The prototype's `default_layout()` is the piece-by-piece reference.

**Blocked by:** 05, 06

**Status:** ready-for-agent

- [ ] The map loads with no error, so every connection is exact; no open joints except the two buffer stops' dead ends
- [ ] Same topology as today: two loops joined by a crossover at each end (the east one mirroring the west), rows a–e, the double slip, the three-way switch and two buffer-stopped sidings
- [ ] Switch states and the train's start chosen so the locomotive runs round the outer loop, as today
- [ ] Manual check per `docs/agents/manual-testing.md`, recorded in `testing-log/`: screenshots of the whole map and of both crossovers, the locomotive running through each crossover and the station rows, and the switch dump lines
