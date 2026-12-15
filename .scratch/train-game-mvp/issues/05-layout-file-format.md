Type: grilling
Status: resolved
Label: wayfinder:grilling
Blocked by: 02, 04

# Layout file format

## Question

What concrete file syntax expresses the representation from [Layout representation model](04-layout-representation.md) so that a human can comfortably hand-edit it and an editor can later write it: JSON, TOML, YAML, or a small custom text format? Where does the piece catalog live (built in or its own file)? Write out the minimal R1 oval and the outer loop of `Gleisplan.jpg` in the chosen format as worked examples.

## Input from resolved tickets

- [Layout representation model](04-layout-representation.md) fixes the in-memory shape: placed pieces with absolute pose + joint connections + state; GameMap size; train start position. The file must express all of it.
- Hand-editing absolute x, y, angle for every piece is painful (end of a 6120 is at (209.545, 68.085) rotated by the previous heading). Option to decide: the file may place a piece **relative to a joint of another piece**, and the loader computes and stores the absolute pose. Also decide degrees vs. radians in the file (in memory: radians, y-up, CCW).
- Connections might be implied by relative placement rather than written twice (they must be mutual in memory).

## Answer

Resolved 2026-12-12 (grilling). No ADR: the choices are easy to reverse while there is no editor.

**Syntax:** JSON, parsed by nlohmann/json with `ignore_comments` (so `//` comments are allowed). File: `gamemaps/default.json`, resolved relative to the executable's directory (`SDL_GetBasePath`; a plain executable with `gamemaps/` copied beside it on every platform, no `.app` bundle: amended 2026-12-15 by [Project skeleton](12-project-skeleton.md)). A command-line override belongs to [Agent verification environment](07-agent-verification-environment.md).

**Units:** mm; angles in **degrees**, CCW, y up (converted to radians on load).

**Top level:**
- `"format": 1`. An unknown version is a load error.
- `"size": [w, h]`. The GameMap spans x ∈ [0, w], y ∈ [0, h], origin bottom-left. It only bounds the camera.
- `"pieces"`: an ordered array of placed pieces.
- `"connections"`: optional array of pairs of joint references, each made mutual. Used for links `attach` doesn't create, e.g. closing a loop. No gap check.
- `"train"`: `{ "start": { "piece", "entry", "distance" }, "speed" }`. `speed` (mm/s, signed: negative backs up; see [Train movement model](06-train-movement-model.md)) is **temporary**, only so motion can be tested without controls; once controls exist, the train starts at rest and the field goes away.

**Placed piece:**
- `type`: catalog number as a string ("6101").
- `id`: optional, unique; needed only if something refers to the piece.
- `state`: optional index, default 0 (only switches will have more than one).
- Placement, exactly one of:
  - `"at": [x, y, angle]`: the piece's origin (joint A) at x, y, its local +x axis at `angle`. **The first piece must use `at`.**
  - `"attach": { "joint"?, "to"? }`: my `joint` (default **A**) touches `to` with opposite heading, and the connection is created both ways. `to` defaults to the **first unconnected joint (letter order) of the previous piece, skipping joint A if that piece was placed with `at`** (otherwise the chain would run backwards from the first piece's origin; to attach to such an A, give an explicit `to`), evaluated at placement time (before `connections`).
  - Neither field present = `"attach": {}`.

**Joint reference:** always the object `{ "piece": <id>, "joint": <letter> }`; joints are letters A, B, C… (A = index 0). In `train.start` it is `piece` + `entry` + `distance`.

**Catalog convention:** piece types are a table in the C++ code keyed by catalog number (MVP: 6101, 6102, 6103, 6120, 6122, 6125, 6127). Joint A is at the local origin with the path leaving along +x; every **curved piece type turns left (CCW) from A to B**. Attaching by B therefore turns right.

**Load errors added here:** unknown `format`; first piece without `at`; unknown id/joint in a reference; duplicate id; a default `to` that can't be resolved (no previous piece, or it has no free joint); a joint connected twice.

**Example** (shows every element; the last piece and the connection both use `start.A`, so this exact snippet would fail the "joint connected twice" check):

```jsonc
// GameMap file: gamemaps/default.json. Lengths in mm, angles in degrees (CCW, y up).
{
  "format": 1,
  "size": [2880, 950],
  "pieces": [
    { "id": "start", "type": "6101", "at": [440, 855, 0] },   // first piece must be absolute
    { "type": "6101" },                                      // my A → previous piece's first free joint (B)
    { "type": "6125", "attach": { "joint": "B" } },          // attached by B: turns right (CW)
    { "type": "6125", "attach": { "joint": "B" } },
    { "id": "last", "type": "6101", "state": 0 },
    { "type": "6101",                                        // explicit target, e.g. starting a branch
      "attach": { "joint": "A", "to": { "piece": "start", "joint": "A" } } }
  ],
  "connections": [
    [ { "piece": "last", "joint": "B" }, { "piece": "start", "joint": "A" } ]
  ],
  "train": { "start": { "piece": "start", "entry": "A", "distance": 50 }, "speed": 200 }
}
```

**Handoff:** writing the full outer loop of `Gleisplan.jpg` (all-R2 variant from [Fleischmann Profi H0 track geometry](03-profi-track-geometry.md)) and a minimal R1 oval in this format is build work, done by the agent, not a decision.
