# 03: Trailing entry throws the switch

**What to build:** a bogie entering a switch through B or C throws the switch to that branch, and the throw lasts. A facing entry (through A) still just follows the state. See [the spec](../spec.md#throwing).

**Blocked by:** 02 (Curved switch piece types on the track)

**Status:** resolved

- [x] Core, test-first (test catalog): a trailing entry from the branch the switch is not set to throws it; a trailing entry from the branch it is already set to changes nothing; a facing entry never throws
- [x] Core, test-first: it works for the leading bogie in both directions of travel (positive and negative speed), and the following bogie takes the same path through the switch
- [x] Core, test-first: computing the rear bogie (walking back from the front bogie) never throws a switch to a state the train isn't using; keep this the pure part, and change states only in the step
- [x] Core, test-first: a bogie already on a switch keeps its path when the switch is thrown
- [x] The way a piece type says "entering here throws to state X" is chosen and noted in the code (data on the piece type, or worked out from the routes)
- [x] `testing-log/` record: on the ticket 02 test GameMap, a trailing entry from the unset branch flips the `switch_<id>` dump line, and a screenshot shows the locomotive coming through the switch on its own track

## Answer

Resolved in f0b0d63. The state to throw to is worked out from the routes (`core/src/locomotive.cpp`). Checks: `testing-log/050`-`053`. Code review fixes: 41f658d.
