# 01: Spring switches

**What to build:** a trailing entry no longer throws a switch: the train passes through to the root and the switch keeps its state. Only the player's click throws. See [the spec](../spec.md#spring-switches-all-switches).

**Blocked by:** none

**Status:** ready-for-agent

- [ ] Core, test-first: a bogie entering a 6174/6175-like test switch through a branch the state doesn't lead to passes to the root, and the state is unchanged after both bogies have passed (forward and backing up)
- [ ] Remove the on-entry throwing (`throwTo`, the `Thrown` undo list in `step`) and the tests that expected a lasting throw; keep `requestThrow` and its "refused while a bogie is on it" tests
- [ ] Default GameMap: `sw-left-outer` starts at C (`"state": 1`); the header comment no longer mentions the automatic throw
- [ ] Update `GLOSSARY.md`: **Throw** is by the player only; **Trailing entry** passes through without throwing
- [ ] Headless check recorded in `testing-log/`: a full lap of the outer loop with every switch state unchanged in the dump
