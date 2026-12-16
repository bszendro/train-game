#pragma once
// A switch's drive box in the world: the player throws the switch by clicking it. World mm.
#include <optional>
#include <vector>

#include "train/locomotive.hpp"

namespace train {

inline constexpr double kDriveBoxLength = 50.0;  // mm, along the box's angle
inline constexpr double kDriveBoxWidth = 14.0;
inline constexpr double kDriveBoxSlack = 4.0;  // click tolerance on every side
inline constexpr double kDriveKnobSize = 6.0;  // square
inline constexpr double kDriveKnobOffset = 3.0;  // from the box centre, across the box

// One drive box of a placed switch: the piece's index and the box's index in its piece type. A
// bare piece index means the piece's first box.
struct DriveBoxRef {
    int piece;
    int box;
    explicit DriveBoxRef(int pieceIndex, int boxIndex = 0) : piece(pieceIndex), box(boxIndex) {}
    bool operator==(const DriveBoxRef&) const = default;
};

// Every drive box of the layout, in piece order, then box order.
std::vector<DriveBoxRef> driveBoxRefs(const Layout& layout);

// A placed switch's drive box: its centre, the direction of its long side and the unit vector
// from the box towards the track.
struct DriveBoxPose {
    Vec2 centre;
    double angle;  // radians
    Vec2 towardTrack;
};

// nullopt for a box the piece doesn't have.
std::optional<DriveBoxPose> driveBoxPose(const Layout& layout, DriveBoxRef ref);

// The centre of the box's knob, which shows the state: away from the track while the state the box
// selects is set, toward it otherwise. nullopt for a box the piece doesn't have.
std::optional<Vec2> driveKnob(const Layout& layout, DriveBoxRef ref);

// The drive box which, grown by `slack` on every side, holds `point`.
std::optional<DriveBoxRef> driveBoxAt(const Layout& layout, Vec2 point, double slack);

// The player's click on a box: throws the switch to the state the box selects, or back to state 0
// if that is already set, and returns true. Refused, changing nothing, while either bogie of the
// locomotive is on the switch, and for a box the piece doesn't have.
bool requestThrow(Layout& layout, DriveBoxRef ref, const std::optional<Locomotive>& loco,
                  double spacing);

}  // namespace train
