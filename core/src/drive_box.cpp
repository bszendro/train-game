#include "train/drive_box.hpp"

#include <cmath>

namespace train {

namespace {

const DriveBox* boxOf(const Layout& layout, DriveBoxRef ref) {
    const auto& boxes = layout.typeOf(ref.piece).driveBoxes;
    if (ref.box < 0 || ref.box >= static_cast<int>(boxes.size())) return nullptr;
    return &boxes[ref.box];
}

}  // namespace

std::vector<DriveBoxRef> driveBoxRefs(const Layout& layout) {
    std::vector<DriveBoxRef> refs;
    for (int i = 0; i < static_cast<int>(layout.pieces().size()); ++i) {
        const int boxes = static_cast<int>(layout.typeOf(i).driveBoxes.size());
        for (int b = 0; b < boxes; ++b) refs.emplace_back(i, b);
    }
    return refs;
}

std::optional<DriveBoxPose> driveBoxPose(const Layout& layout, DriveBoxRef ref) {
    const DriveBox* box = boxOf(layout, ref);
    if (!box) return std::nullopt;
    const PlacedPiece& p = layout.pieces()[ref.piece];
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

std::optional<Vec2> driveKnob(const Layout& layout, DriveBoxRef ref) {
    const auto box = driveBoxPose(layout, ref);
    if (!box) return std::nullopt;
    const bool set = layout.pieces()[ref.piece].state == boxOf(layout, ref)->selects;
    const double off = set ? -kDriveKnobOffset : kDriveKnobOffset;
    return Vec2{box->centre.x + box->towardTrack.x * off, box->centre.y + box->towardTrack.y * off};
}

std::optional<DriveBoxRef> driveBoxAt(const Layout& layout, Vec2 point, double slack) {
    for (const DriveBoxRef ref : driveBoxRefs(layout)) {
        const auto box = driveBoxPose(layout, ref);
        // The point in the box's own frame.
        const double dx = point.x - box->centre.x, dy = point.y - box->centre.y;
        const double c = std::cos(box->angle), s = std::sin(box->angle);
        if (std::abs(c * dx + s * dy) <= kDriveBoxLength / 2 + slack &&
            std::abs(c * dy - s * dx) <= kDriveBoxWidth / 2 + slack)
            return ref;
    }
    return std::nullopt;
}

bool requestThrow(Layout& layout, DriveBoxRef ref, const std::optional<Locomotive>& loco,
                  double spacing) {
    const DriveBox* box = boxOf(layout, ref);
    if (!box) return false;
    if (loco) {
        if (loco->front.piece == ref.piece) return false;
        const auto rear = rearBogie(layout, loco->front, spacing);
        if (rear && rear->piece == ref.piece) return false;
    }
    const int state = layout.pieces()[ref.piece].state;
    layout.setState(ref.piece, state == box->selects ? 0 : box->selects);
    return true;
}

}  // namespace train
