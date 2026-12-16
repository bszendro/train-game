# 01: Spring switches

**What to build:** a trailing entry no longer throws a switch: the train passes through to the root and the switch keeps its state. Only the player's click throws. See [the spec](../spec.md#spring-switches-all-switches).

**Blocked by:** none

**Status:** resolved

- [x] Core, test-first: a bogie entering a 6174/6175-like test switch through a branch the state doesn't lead to passes to the root, and the state is unchanged after both bogies have passed (forward and backing up)
- [x] Remove the on-entry throwing (`throwTo`, the `Thrown` undo list in `step`) and the tests that expected a lasting throw; keep `requestThrow` and its "refused while a bogie is on it" tests
- [x] Default GameMap: `sw-left-outer` starts at C (`"state": 1`); the header comment no longer mentions the automatic throw
- [x] Update `GLOSSARY.md`: **Throw** is by the player only; **Trailing entry** passes through without throwing
- [x] Headless check recorded in `testing-log/`: a full lap of the outer loop with every switch state unchanged in the dump

## Answer

A trailing entry now passes through to the root and leaves the switch state alone. `throwTo`, the `Thrown` undo list and `walkEntering` are gone, and `step` takes a `const Layout&`, so the train cannot throw anything by construction. `requestThrow` is unchanged. Tests that only checked the old throw or its undo were replaced by one test over both states, both branches, forward and backing up, or removed where a `const Layout&` makes them vacuous. The default map's header comment never mentioned the automatic throw, so it needed no edit. Headless checks: `testing-log/090-spring-switches-outer-lap.md` and `091-spring-switch-trailing-lap.md`.
