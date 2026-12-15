Type: grilling
Status: resolved
Label: wayfinder:grilling
Blocked by: 03, 04

# Train movement model

## Question

How does the train move along the layout? Cover: how a position on the track is expressed (placed piece + distance along it, or distance along a precomputed route), how the train finds its route through the connection structure (and how that will extend to switches later), how each vehicle's two bogie points and coupling gaps are kept at fixed track distances, where the train is placed initially and in which direction, its speed, and frame-rate independence.

## Input from the user and resolved tickets

The user's own design (Motion section of [user-representation-notes.md](../research/user-representation-notes.md)) already proposes most of the answer:
- Bogie position = (placed piece, entry joint, distance travelled on the path); see [Layout representation model](04-layout-representation.md).
- The train is represented by its front bogie; all bogies behind are computed from known distances. Each GameMap stores the initial front bogie. Single train.
- Speed is one number in mm/s, no acceleration in the first version.
- Moving must carry the remainder across any number of pieces (tiny gap-filling pieces later), following connections; gaps between connected joints are simply jumped.
- After moving the front bogie, recompute all bogies; if any would be off the track, revert the front bogie and set speed to 0. Loading fails if the initial position violates this.
- MVP: only the locomotive, single bogie, drawn as a box centred on it.

Still to settle here: distances between bogies measured along the track vs. straight-line; how walking *backwards* from a bogie picks the previous piece's path (reverse of entry/exit given the state); the exact definition of "off the track" (reaching an unconnected joint or a path with no exit); initial direction; the MVP speed value; frame-rate independence (variable vs. fixed timestep, which also matters for [Agent verification environment](07-agent-verification-environment.md) screenshots).

## Answer

Resolved 2026-12-13 (grilling). Amends the piece type model and the bogie position from [Layout representation model](04-layout-representation.md); a consequence note was added to [ADR 0002](../../../docs/adr/0002-layout-stores-poses-and-connections.md). Terms follow `GLOSSARY.md`.

**Piece type (amended).** Path geometry is taken out of the states:

```
PieceType
  joints:  [ {pos, outward angle} ]                    // A, B, C… (indices 0, 1, 2…)
  paths:   (entry, exit) → {line|arc, length}          // geometry, independent of state
  states:  [ { draw, route: entry → exit | null } ]    // which path a bogie takes on entering
```

- `paths` keys are always two real joints. **Every path's reverse is also a path** (same line or arc, parameterization reversed).
- `route[J] = null` (`kDeadEnd = -1` or similar named constant in code, never a bare -1) means the piece type **cannot be entered through J in that state**. This covers buffer stops (visual only: no paths, `route[A] = null`, a train running into one stops at its joint even if the real Fleischmann piece has some track) and later pieces that can only be entered in some states (e.g. a turntable).
- Switches route **every** joint in every state: trailing in through the branch that's set the other way follows that branch (as in reality). It does **not** throw the switch yet; throwing on trailing is later switch behaviour.
- Example, left switch with A (toe), B (straight), C (branch): `paths` = A→B, B→A, A→C, C→A; state "straight": A→B, B→A, C→A; state "branch": A→C, C→A, B→A.

**Bogie position:** (placed piece, entry joint, exit joint, s), with s ∈ [0, path length] measured from the entry joint. The entry and exit joints key the path directly, so a position never contains `null` and stays valid whatever the piece's state does. The **state is read only when a bogie enters a piece**; once on a path the bogie stays on it until it leaves. All core numbers (poses, distances, s, speed) are `double`; conversion to `float` happens only when handing points to `ImDrawList`.

**Train:** represented by its front bogie. Every other bogie sits at a fixed **along-track** offset behind it (in the locomotive's facing sense), computed by walking from the front bogie. How vehicle data (length, bogie spacing, coupling gap) turns into these offsets is deferred to the wagon effort. MVP: one locomotive with a single bogie, so there are no offsets.

**Walking by a signed distance d** (carried over any number of pieces; gaps between connected joints are jumped, per ADR 0002):
- Forward: s += d. While s > length: leave through the **exit** joint; follow its connection to joint J of the next piece; take `route[J] = X` in that piece's current state; new position (J, X, s − length).
- Backward: s −= |d|. While s < 0: leave through the **entry** joint; follow its connection to J; take `route[J] = X`; new position **(X, J, length(X→J) − remainder)**. This needs the path X→J, which the reversal rule guarantees.
- Reaching exactly s = length or s = 0 is still on the track.

**Off the track:** leaving through an **unconnected joint**, or entering through a joint whose route is **`null`** in the piece's current state. After moving the front bogie and recomputing all bogies, if any is off the track the front bogie is reverted to its previous position and speed set to 0. No message in the MVP (the test layouts are closed loops).

**Start:** from `train.start` `{piece, entry, distance}`: the path is (entry, `route[entry]`) in the piece's current state; `distance` ∈ [0, path length]. Loading fails if the route for `entry` is `null`, the distance is out of range, or any bogie would be off the track.

**Direction and speed:** the sign of `speed` (mm/s) is the direction. Positive = the locomotive's front leads (at start: away from `train.start.entry`); negative = backing up. The front bogie stays the reference either way. The temporary `train.speed` file field may be negative. The example GameMaps use **300 mm/s** (≈ 90 km/h at H0 1:87; an R1 oval lap ≈ 8 s). No acceleration.

**Time:** variable timestep: each frame the front bogie moves `speed × dt`, dt = real elapsed time clamped to **0.1 s** (no long jump after a stall). Exact reproducibility is not a requirement; [Agent verification environment](07-agent-verification-environment.md) may add a command-line fixed-dt override for screenshots.

**Drawing pose:** a bogie's point is the path's point at t = s / length; its heading is the path's tangent in the **locomotive's facing direction** (not the direction of travel when backing). The MVP box is centred on the bogie and rotated to that heading; its size and colour belong to track rendering.

**Amended 2026-12-15** (user decision while working [Track and locomotive rendering](09-track-rendering.md), to fix the single-bogie box overhanging curves): the MVP locomotive has **two bogies**.
- **Rear bogie:** the front bogie walked back by the locomotive's bogie spacing, **100 mm** (from [Fleischmann Profi H0 track geometry](03-profi-track-geometry.md)), recomputed every frame with the backward walk above. The spacing is a constant in code; deriving offsets from vehicle data for wagons and couplings stays deferred to the wagon effort.
- **Off the track / start:** unchanged rules, now with two bogies to check ("any bogie").
- **Drawing pose (replaces "centred on the bogie"):** the box is centred on the midpoint of the two bogie points and rotated along the chord rear → front (which is the locomotive's facing direction). On R1 the body's middle then sits ≈3.5 mm inside the centreline and its ends ≈9 mm outside, like a real locomotive.
- **References to "the locomotive's position"** (camera start, state dump's piece / entry / exit / s / x / y / heading) mean the **front bogie**; the dump also gets the rear bogie's world x / y. Precision isn't needed there.
