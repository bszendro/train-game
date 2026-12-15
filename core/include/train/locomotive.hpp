#pragma once
// Train movement: a bogie's position on the layout, signed walking, the locomotive's two
// bogies, and the per-frame time step. Poses are world mm and radians, all `double`.
#include <optional>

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

// The rear bogie: the front bogie walked back by `spacing`.
std::optional<BogiePos> rearBogie(const Layout& layout, const BogiePos& front, double spacing);

// Body pose: midpoint of the bogie points, direction rear -> front.
Pose bodyPose(Vec2 rear, Vec2 front);

struct Locomotive {
    BogiePos front;
    double speed = 0;  // mm/s, signed
};

// One frame: the front bogie moves speed * min(dt, kMaxDt). If either bogie would be off the
// track the front bogie stays where it was and the speed becomes 0.
void step(const Layout& layout, Locomotive& loco, double dt, double spacing);

}  // namespace train
