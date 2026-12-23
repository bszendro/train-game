#include <catch2/catch_test_macros.hpp>

#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/piece_image.hpp"

using namespace train;
using namespace train::testing;

namespace {
constexpr double pi = std::numbers::pi;

// The world point of pixel `px` of an image placed at `c`.
Vec2 worldOf(const PieceImage& image, const ImageCorners& c, Vec2 px) {
    const double fx = px.x / image.size.x, fy = px.y / image.size.y;
    return {c.topLeft.x + fx * (c.topRight.x - c.topLeft.x) + fy * (c.bottomLeft.x - c.topLeft.x),
            c.topLeft.y + fx * (c.topRight.y - c.topLeft.y) + fy * (c.bottomLeft.y - c.topLeft.y)};
}

// 120 x 40 px, joint A 10 px in from the left, 5 px below the middle, pointing left.
const PieceImage kImage{{120, 40}, {10, 25}, 12, 1};
}  // namespace

TEST_CASE("an image's corners lie around its joint A, with image y down and world y up") {
    const ImageCorners c = placeImage(kImage, {{0, 0}, pi});
    requireNear(c.topLeft, {-10, 25});
    requireNear(c.topRight, {110, 25});
    requireNear(c.bottomRight, {110, -15});
    requireNear(c.bottomLeft, {-10, -15});
}

TEST_CASE("an image placed on a turned piece's joint A puts its joint B pixel on joint B") {
    // kImage's pixel (110, 25) is 100 mm ahead of joint A: an S100's joint B.
    for (double angle : {pi / 2, pi / 12}) {
        Layout l(testCatalog());
        const int p = l.placeAt("S100", 30, -40, angle);
        const ImageCorners c = placeImage(kImage, l.jointPose({p, 0}));
        requireNear(worldOf(kImage, c, {110, 25}), l.jointPose({p, 1}).pos);
    }
}

TEST_CASE("an image at 2 px per mm is placed at half the size") {
    PieceImage image = kImage;
    image.pxPerMm = 2;
    const ImageCorners c = placeImage(image, {{0, 0}, pi});
    requireNear(c.topLeft, {-5, 12.5});
    requireNear(c.bottomRight, {55, -7.5});
}

TEST_CASE("an image whose joint A points down is placed like the same image turned") {
    // kImage turned a quarter counter-clockwise on screen: pixel (x, y) moves to (y, 120 - x).
    const PieceImage turned{{40, 120}, {25, 110}, 18, 1};
    const JointPose a{{30, -40}, pi / 3};
    const ImageCorners c = placeImage(turned, a), plain = placeImage(kImage, a);
    requireNear(c.topLeft, plain.topRight);
    requireNear(c.topRight, plain.bottomRight);
    requireNear(c.bottomRight, plain.bottomLeft);
    requireNear(c.bottomLeft, plain.topLeft);
}
