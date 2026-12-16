#include "train/drive_box.hpp"

#include <cmath>

namespace train {

std::optional<DriveBoxPose> driveBoxPose(const Layout& layout, int piece) {
    const auto& box = layout.typeOf(piece).driveBox;
    if (!box) return std::nullopt;
    const PlacedPiece& p = layout.pieces()[piece];
    const double angle = p.angle + box->angle;
    Vec2 centre = toWorld(p, box->centre);
    Vec2 toward{-std::sin(angle) * box->trackSide, std::cos(angle) * box->trackSide};
    if (p.flipDriveBox) {
        centre.x += 2 * box->trackDistance * toward.x;
        centre.y += 2 * box->trackDistance * toward.y;
        toward = {-toward.x, -toward.y};
    }
    return DriveBoxPose{centre, angle, toward};
}

std::optional<Vec2> driveKnob(const Layout& layout, int piece) {
    const auto box = driveBoxPose(layout, piece);
    if (!box) return std::nullopt;
    const double off = layout.pieces()[piece].state == 0 ? kDriveKnobOffset : -kDriveKnobOffset;
    return Vec2{box->centre.x + box->towardTrack.x * off, box->centre.y + box->towardTrack.y * off};
}

std::optional<int> driveBoxAt(const Layout& layout, Vec2 point, double slack) {
    for (int i = 0; i < static_cast<int>(layout.pieces().size()); ++i) {
        const auto box = driveBoxPose(layout, i);
        if (!box) continue;
        // The point in the box's own frame.
        const double dx = point.x - box->centre.x, dy = point.y - box->centre.y;
        const double c = std::cos(box->angle), s = std::sin(box->angle);
        if (std::abs(c * dx + s * dy) <= kDriveBoxLength / 2 + slack &&
            std::abs(c * dy - s * dx) <= kDriveBoxWidth / 2 + slack)
            return i;
    }
    return std::nullopt;
}

bool requestThrow(Layout& layout, int piece, const std::optional<Locomotive>& loco,
                  double spacing) {
    const int states = static_cast<int>(layout.typeOf(piece).states.size());
    if (states < 2) return false;
    if (loco) {
        if (loco->front.piece == piece) return false;
        const auto rear = rearBogie(layout, loco->front, spacing);
        if (rear && rear->piece == piece) return false;
    }
    layout.setState(piece, (layout.pieces()[piece].state + 1) % states);
    return true;
}

}  // namespace train
