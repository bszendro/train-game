# Layout stores both piece poses and joint connections, without gap checks

**Status:** Superseded by [ADR-0003](0003-exact-track-system.md) and [ADR-0004](0004-fleischmann-retired.md).

Each placed piece stores its own absolute position and angle (for rendering) **and** explicit connections from its joints to other pieces' joints (for movement), rather than deriving poses by chaining from an anchor piece. Real track doesn't fit perfectly (the catalog's own outer loop misses by ~13 mm), and a future editor will fill gaps with custom pieces; until then a bogie simply jumps from one connected joint to the next, however far apart they are.

## Consequences

- Poses and connections can disagree; loading deliberately does **not** check that connected joints coincide. A badly placed piece shows as a visible jump, not a load error.
- Loading does check that connections are mutual and that piece types and joint indices exist.
- Movement follows connections only; rendering uses poses only.
- Movement and the state are decoupled: a piece type's paths are keyed by (entry joint, exit joint), and a state only says which path a bogie takes when it **enters** through a joint (or that it can't enter there). A bogie position names its path by both joints, so it stays valid when a switch changes state under it. See [Train movement model](../../.scratch/train-game-mvp/issues/06-train-movement-model.md).

## Superseded for exact-system maps

This holds for Fleischmann maps. For maps on the exact track system it is superseded by [ADR-0003](0003-exact-track-system.md), where every connection is checked by exact equality and a mismatch is a load error.
