Type: grilling
Status: resolved
Label: wayfinder:grilling
Blocked by: 03

# Layout representation model

## Question

How is a layout represented in memory and conceptually: a connection graph (each placed piece names which endpoint of which other piece it attaches to; positions are computed by chaining from an anchored piece) or absolute placement (each placed piece has x, y and rotation; connections are found by coincident endpoints), or a hybrid?

Must cover: how piece types declare their endpoints (switch-ready: 3+ endpoints), how a piece can be flipped/mirrored, how the anchor pose is set, how closing a loop is checked (tolerance), what counts as an invalid layout, and whether the GameMap's size is declared or derived from the layout's bounds.

Input from [Fleischmann Profi H0 track geometry](03-profi-track-geometry.md): the real plan's outer loop with its curved switches misses closing by ~13 mm (real track absorbs this in joint play). Decide whether the representation tolerates such gaps (closure tolerance ~15 mm, or an adjustable-length piece like 6110), or whether the acceptance layout uses the all-R2 variant that closes exactly.

## Answer

Resolved 2026-12-12 (grilling). Main input: the user's own notes, archived at [user-representation-notes.md](../research/user-representation-notes.md). Recorded as [ADR 0002: Layout stores both piece poses and joint connections, without gap checks](../../../docs/adr/0002-layout-stores-poses-and-connections.md). Terms follow `GLOSSARY.md` (Joint, Connection, State, Path, Bogie).

**Model: hybrid.** A GameMap holds its size, the layout and the train's starting position.
- **Placed piece:** id/index, absolute position and angle, piece type id, current state index, and one connection slot per joint: (target piece, target joint), or none for an unconnected joint.
- **Piece type:** joints (local position + outward angle); one or more states; per state a drawing function (procedural for now) and, per entry joint, a path, its length (derived) and the exit joint (none for a buffer stop).
- **Path:** a line (start, end) or an arc stored as **centre, radius, start angle, signed sweep** in the piece's local frame (point(t) = c + r·(cos(a₀+t·sweep), sin(a₀+t·sweep)); length = r·|sweep|). t ∈ [0,1] is proportional to distance, so t = s / length.
- **No mirror flag:** a mirrored arc equals a rotated one; handed switches are separate piece types.

**Coordinates:** millimetres, **y up**, angles in radians in (−π, π], 0 = +x, CCW positive. The camera flips y to screen.

**Gaps:** poses and connections may disagree. **No distance/angle check** between connected joints; a bogie jumps across. Gap-filling pieces are for a future editor.

**Load fails on:** non-mutual connections, unknown piece type, unknown joint index (plus the train-start check owned by [Train movement model](06-train-movement-model.md)). **Not** on pieces sticking out past the GameMap edge.

**GameMap size:** declared; used to bound the camera only.

**Scope change:** the MVP draws only the locomotive, with a single bogie, as a box centred on it and rotated to the path heading. Wagons are dropped from the MVP; the model still allows 1–2 bogies per vehicle and several vehicles per train.

**Bogie position** (detail for [Train movement model](06-train-movement-model.md)): (placed piece, entry joint, distance travelled along the path); the path is selected by entry joint + the piece's current state.

**Amended 2026-12-13** by [Train movement model](06-train-movement-model.md): path geometry moves out of the states (piece type = joints, `paths: (entry, exit) → geometry`, per state `route: entry → exit | null`, where `null` means "cannot be entered here"), and the bogie position becomes (placed piece, entry joint, exit joint, s).

**Amended 2026-12-15** by [Train movement model](06-train-movement-model.md): the MVP locomotive has **two bogies** 100 mm apart, the box centred between them; the single-bogie scope cut above is withdrawn (wagons stay out of the MVP).
