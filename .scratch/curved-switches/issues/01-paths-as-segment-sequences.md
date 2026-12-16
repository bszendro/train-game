# 01: Paths as segment sequences

**What to build:** a path becomes a sequence of line and arc segments joined end to end, so a switch branch can be "straight, then curve". See [the spec](../spec.md#paths-become-segment-sequences). Nothing changes on screen: every existing piece becomes a one-segment path.

**Blocked by:** none

**Status:** resolved

- [x] Core, test-first: a path's length is the sum of its segments' lengths
- [x] Core, test-first: `pointAt(t)` is proportional to distance over the whole sequence, including at segment boundaries and at t = 0 and t = 1; the heading is continuous across a tangent line→arc boundary
- [x] Core, test-first: `reversed()` reverses the order of the segments and each segment, and stays consistent with `pointAt` (point at t on the reverse = point at 1 − t)
- [x] Core, test-first: a bogie walks across a two-segment path forward and backward. Add a two-segment test piece to the test catalog (e.g. a line then an arc), never Fleischmann values
- [x] Track drawing draws every segment of every path: ballast, sleepers (evenly spaced over the whole path) and rails
- [x] Existing catalog pieces and test GameMaps behave exactly as before: all unit tests green; a `testing-log/` record compares a screenshot and dump of the default GameMap with the previous ones

## Answer

Resolved in c59b6e5. `train::Segment` and segment sequences in `Path`. Checks: `testing-log/034`, `035`. Code review fixes: 41f658d.
