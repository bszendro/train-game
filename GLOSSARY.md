# Model Train Game

A top-down 2D game of a model railway: track laid out on a game map, with a train running on it.

## Language

### The world

**GameMap**:
The stage where everything in a game session happens: a sized area seen from above and scrolled by the player, holding a layout and the train's starting position.
_Avoid_: Table, board, map (alone), level

**Layout**:
The track part of a GameMap: its placed pieces and the connections between their joints.
_Avoid_: Map, track plan, Gleisplan

**Camera**:
The player's view onto the GameMap: scrolled, never zoomed, at one fixed scale (window points per mm, `kPointsPerMm`).
_Avoid_: Viewport, view (alone)

### Track

**Piece type**:
A catalog track element with fixed geometry (joints, states and paths). Its ID is descriptive (G250, BW30L) and not necessarily a real article number.
_Avoid_: Element, tile, part

**Placed piece**:
One instance of a piece type in a layout, with its own position, angle, current state and joint connections.
_Avoid_: Segment, tile

**Track piece**:
Umbrella term for a piece type or placed piece when the distinction doesn't matter.

**Straight piece** / **Curved piece**:
The two kinds of piece with a single path: a line, or an arc.
_Avoid_: "curve" for the piece

**Switch**:
A piece type with more than one state, whose paths depend on the state.
_Avoid_: Turnout, point

**Double slip**:
A switch of two crossing paths with a slip path at each acute corner: in one state a bogie goes straight across, in the other it turns off onto the crossing path. It has no root.

**Buffer stop**:
The piece that ends a dead-end track: one joint and no path, so a bogie can't enter it.

**Joint**:
A point on a piece where it can connect to a joint of another piece, with a direction pointing out of the piece.
_Avoid_: Endpoint, connector, end

**Anchor piece**:
The one placed piece in a layout that has an absolute pose; every other piece is placed by attaching one of its joints to a placed joint.
_Avoid_: Origin piece, root (reserved for switches)

**Body**:
A piece's ballast bed: 32.8 mm wide, ending square at each joint.
_Avoid_: Bed, footprint

**Trim**:
The part of a piece's body cut away in the strip ahead of one of its joints, where the piece attached there goes (the curved switches' B end).
_Avoid_: Cutout, notch

**Connection**:
The mutual link between a joint of one placed piece and a joint of another.

**Free joint**:
A joint of a placed piece with no connection yet.
_Avoid_: Open joint

**State**:
A setting of a piece type that decides, for each joint, which path a bogie entering there takes, or that the piece can't be entered there; plain pieces have exactly one.
_Avoid_: Position (of a switch)

**Path**:
The line a bogie follows through a piece from an entry joint to an exit joint: a sequence of segments, each a line or an arc, joined end to end. Every path can also be travelled in reverse, as the path from its exit joint back to its entry joint.
_Avoid_: Curve, route (reserved for a train's way through the whole layout)

**Segment**:
One line or arc of a path.

**Root** / **Branch**:
On a switch, the root is the joint where its paths split (joint A); a branch is any other joint (B, C, …) together with the path from the root to it. The double slip 6164 has no root, and so no branches.

**Facing entry** / **Trailing entry**:
A bogie entering a switch through its root (facing: it follows the switch's state), or through a branch (trailing: it passes through to the root and the switch keeps its state, as with a spring switch).

**Throw**:
To change a switch's state. Only the player throws.
_Avoid_: Toggle, set, flip

**Drive box**:
A small grey box beside a switch with a black knob; a switch may have several. Each box selects one state: its knob shows whether that state is set, and clicking it throws the switch to that state, or back to its first state if it is already set, unless the train is on the switch.
_Avoid_: Lever, motor, button

**Piece image**:
A picture of a piece type, drawn in place of its procedural ballast, sleepers and rails, placed by its joint A and a scale.
_Avoid_: Sprite, texture, tile

**Calibration overlay**:
Thin procedural rails, Body outline and joint ticks drawn over a piece image while it is being lined up with its piece type's geometry.
_Avoid_: Debug lines, guides

### Rolling stock

**Train**:
A locomotive together with any wagons coupled behind it.
_Avoid_: Consist

**Locomotive**:
The powered vehicle at the head of a train.
_Avoid_: Engine, loco

**Wagon**:
An unpowered vehicle pulled by the locomotive.
_Avoid_: Car, carriage

**Bogie**:
A point of a vehicle that rides along paths; a vehicle has one or two.
_Avoid_: Axle, wheel
