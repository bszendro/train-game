#pragma once
// A switch's drive box in the world: the player throws the switch by clicking it. World mm.
#include <optional>

#include "train/locomotive.hpp"

namespace train {

inline constexpr double kDriveBoxLength = 50.0;  // mm, along the box's angle
inline constexpr double kDriveBoxWidth = 14.0;
inline constexpr double kDriveBoxSlack = 4.0;  // click tolerance on every side
inline constexpr double kDriveKnobSize = 6.0;  // square
inline constexpr double kDriveKnobOffset = 3.0;  // from the box centre, across the box

// A placed switch's drive box: its centre, the direction of its long side and the unit vector
// from the box towards the track.
struct DriveBoxPose {
    Vec2 centre;
    double angle;  // radians
    Vec2 towardTrack;
};

// nullopt for a piece without a drive box.
std::optional<DriveBoxPose> driveBoxPose(const Layout& layout, int piece);

// The centre of the box's knob, which shows the state: toward the track in state 0 (B), away
// from it in state 1 (C). nullopt for a piece without a drive box.
std::optional<Vec2> driveKnob(const Layout& layout, int piece);

// The switch whose drive box, grown by `slack` on every side, holds `point`.
std::optional<int> driveBoxAt(const Layout& layout, Vec2 point, double slack);

// The player's throw: throws the switch to its other state and returns true. Refused,
// changing nothing, while either bogie of the locomotive is on it, and for a piece that isn't a switch.
bool requestThrow(Layout& layout, int piece, const std::optional<Locomotive>& loco, double spacing);

}  // namespace train
