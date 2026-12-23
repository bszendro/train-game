#include "train/piece_image.hpp"

#include <cmath>
#include <numbers>

namespace train {

ImageCorners placeImage(const PieceImage& image, const JointPose& a) {
    // A pixel, as mm from joint A with y up, rotated so the image's joint A points along a.angle.
    const double turn = a.angle - image.jointAHeading * std::numbers::pi / 12;
    const double c = std::cos(turn), s = std::sin(turn);
    auto world = [&](double px, double py) {
        const double u = (px - image.jointA.x) / image.pxPerMm;
        const double v = (image.jointA.y - py) / image.pxPerMm;
        return Vec2{a.pos.x + c * u - s * v, a.pos.y + s * u + c * v};
    };
    const double w = image.size.x, h = image.size.y;
    return {world(0, 0), world(w, 0), world(w, h), world(0, h)};
}

}  // namespace train
