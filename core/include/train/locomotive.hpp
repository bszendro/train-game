#pragma once
// Train movement: a bogie's position on the layout, signed walking, the locomotive's two
// bogies, and the per-frame time step. Poses are world mm and radians, all `double`.
#include <optional>
#include <string>

#include "train/layout.hpp"

namespace train {

// The game's tuning values; tests pass their own.
inline constexpr double kBogieSpacing = 100.0;  // mm, along the track
inline constexpr double kMaxDt = 0.1;           // s, clamp for one step

// A bogie on the path (entry -> exit) of a placed piece, s mm from the entry joint.
// Entry and exit are always the locomotive's facing direction: the path is travelled forward
// when the locomotive's front leads, and walking backward crosses joints into (X, J) paths.
struct BogiePos {
    int piece = 0;
    int entry = 0;
    int exit = 0;
    double s = 0;
    bool operator==(const BogiePos&) const = default;
};

struct Pose {
    Vec2 pos;
    double heading;  // radians CCW, the locomotive's facing direction
};

// The exit joint taken by a bogie entering `piece` (a valid index) through `joint`, by the
// piece's current state; kDeadEnd where it can't be entered or the joint is out of range.
int routeOf(const Layout& layout, int piece, int joint);

// Length of the bogie's path, or nullopt if the piece has no such path.
std::optional<double> pathLength(const Layout& layout, int piece, int entry, int exit);

// The bogie entering `piece` through `entry` (path chosen by the piece's current state), s from
// the entry joint. nullopt if the piece or entry is unknown, the route is "can't enter", or
// s is outside [0, path length].
std::optional<BogiePos> enterAt(const Layout& layout, int piece, int entry, double s);

Pose poseAt(const Layout& layout, const BogiePos& pos);

// Moves by a signed distance (forward positive), across any number of pieces. The state is
// read only when a bogie enters a piece. nullopt = off the track.
std::optional<BogiePos> walk(const Layout& layout, BogiePos pos, double distance);

// Body pose: midpoint of the bogie points, direction rear -> front.
Pose bodyPose(Vec2 rear, Vec2 front);

// Both bogies are stored: each keeps the route it actually travelled. Worked out from the front,
// the rear would take a switch's current state when walking back across its root, not the branch
// the train came in on. They stay on one route because a switch can't be thrown while either
// bogie is on it, and every switch path is longer than the bogie spacing.
struct Locomotive {
    BogiePos front;
    BogiePos rear;
    double speed = 0;  // mm/s, signed
};

// A locomotive with its front bogie at `front` and its rear bogie the front walked back by
// `spacing`, by the switch states now. nullopt if the rear bogie would be off the track.
std::optional<Locomotive> placeLocomotive(const Layout& layout, const BogiePos& front, double speed,
                                          double spacing);

// One frame: both bogies move speed * min(dt, kMaxDt). If either would be off the track, both
// stay where they were and the speed becomes 0. The train never throws a switch.
void step(const Layout& layout, Locomotive& loco, double dt);

// The locomotive's state dump lines (loco_* for the front bogie, rear_x/rear_y for the rear),
// each ending in '\n'; numbers have 3 decimals, heading in degrees.
std::string describe(const Layout& layout, const Locomotive& loco);

}  // namespace train
