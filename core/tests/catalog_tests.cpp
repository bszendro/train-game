// The station-track piece types of the built-in catalog, against the spec's geometry.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <numbers>

#include "tolerance.hpp"
#include "train/catalog.hpp"
#include "train/drive_box.hpp"

using namespace train;
using namespace train::testing;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double kPi = std::numbers::pi;
constexpr double k18 = kPi / 10;

// The R647 18 degree arc from the origin, turning left: 647 sin 18, 647 (1 - cos 18), 647 pi / 10.
constexpr Vec2 kArcEnd{199.93399536059098, 31.66643395703564};
constexpr double kArcLength = 203.26104468725962;

void requireJoint(const Joint& joint, Vec2 pos, double angle) {
    requireNear(joint.pos, pos);
    requireSameAngle(joint.angle, angle);
}

// The path runs from the entry joint to the exit joint, arriving along the exit's outward angle.
void requirePath(const PieceType& t, int entry, int exit, double length) {
    const Path& path = t.paths.at({entry, exit});
    REQUIRE_THAT(path.length(), WithinAbs(length, kTolerance));
    requireNear(path.pointAt(0), t.joints.at(entry).pos);
    requireNear(path.pointAt(1), t.joints.at(exit).pos);
    requireSameAngle(path.headingAt(0), t.joints.at(entry).angle + kPi);
    requireSameAngle(path.headingAt(1), t.joints.at(exit).angle);
}

}  // namespace

TEST_CASE("the 6114 is a plain 100 mm straight") {
    const PieceType t = fleischmannCatalog().at("6114");
    REQUIRE(t.joints.size() == 2);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], {100, 0}, 0);
    requirePath(t, 0, 1, 100);
    REQUIRE(t.states.size() == 1);
}

TEST_CASE("the 6138 is an R647 curve of 18 degrees") {
    const PieceType t = fleischmannCatalog().at("6138");
    REQUIRE(t.joints.size() == 2);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], kArcEnd, k18);
    requirePath(t, 0, 1, kArcLength);
}

TEST_CASE("the 6170 is a left point: 200 mm straight to B, a 6138 to C") {
    const PieceType t = fleischmannCatalog().at("6170");
    REQUIRE(t.joints.size() == 3);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], {200, 0}, 0);
    requireJoint(t.joints[2], kArcEnd, k18);
    requirePath(t, 0, 1, 200);
    requirePath(t, 0, 2, kArcLength);
    REQUIRE(t.states.size() == 2);
    REQUIRE(t.states[0].route == std::vector<int>{1, 0, 0});  // B
    REQUIRE(t.states[1].route == std::vector<int>{2, 0, 0});  // C
}

TEST_CASE("the 6171 is the 6170's mirror image") {
    const PieceType t = fleischmannCatalog().at("6171");
    REQUIRE(t.joints.size() == 3);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], {200, 0}, 0);
    requireJoint(t.joints[2], {kArcEnd.x, -kArcEnd.y}, -k18);
    requirePath(t, 0, 1, 200);
    requirePath(t, 0, 2, kArcLength);
    REQUIRE(t.states.size() == 2);
    REQUIRE(t.states[0].route == std::vector<int>{1, 0, 0});
    REQUIRE(t.states[1].route == std::vector<int>{2, 0, 0});
}

// The box is beside the root half, 37 mm from the straight on the side away from the branch.
TEST_CASE("a standard point's drive box is away from its branch, with the knob toward it in B") {
    for (const auto& [type, side] : {std::pair{"6170", -1.0}, std::pair{"6171", 1.0}}) {
        Layout l(fleischmannCatalog());
        const int point = l.placeAt(type, 0, 0, 0);
        const auto box = driveBoxPose(l, point);
        REQUIRE(box);
        requireNear(box->centre, {60, side * 37});
        requireSameAngle(box->angle, 0);
        requireNear(box->towardTrack, {0, -side});
        requireNear(*driveKnob(l, point), {60, side * (37 - kDriveKnobOffset)});
        l.setState(point, 1);
        requireNear(*driveKnob(l, point), {60, side * (37 + kDriveKnobOffset)});
    }
}

TEST_CASE("the 6157 is a three-way point: straight to B, a 6138 left to C and right to D") {
    const PieceType t = fleischmannCatalog().at("6157");
    REQUIRE(t.joints.size() == 4);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], {200, 0}, 0);
    requireJoint(t.joints[2], kArcEnd, k18);
    requireJoint(t.joints[3], {kArcEnd.x, -kArcEnd.y}, -k18);
    requirePath(t, 0, 1, 200);
    requirePath(t, 0, 2, kArcLength);
    requirePath(t, 0, 3, kArcLength);
    REQUIRE(t.states.size() == 3);
    REQUIRE(t.states[0].route == std::vector<int>{1, 0, 0, 0});  // B
    REQUIRE(t.states[1].route == std::vector<int>{2, 0, 0, 0});  // C
    REQUIRE(t.states[2].route == std::vector<int>{3, 0, 0, 0});  // D
}

// One box beside the root half on each side, mirror images; the left one selects the left branch.
TEST_CASE("the 6157's drive boxes are on both sides, the left one selecting C, the right one D") {
    Layout l(fleischmannCatalog());
    const int point = l.placeAt("6157", 0, 0, 0);
    requireNear(driveBoxPose(l, {point, 0})->centre, {60, 37});
    requireNear(driveBoxPose(l, {point, 0})->towardTrack, {0, -1});
    requireNear(driveBoxPose(l, {point, 1})->centre, {60, -37});
    requireNear(driveBoxPose(l, {point, 1})->towardTrack, {0, 1});
    REQUIRE_FALSE(driveBoxPose(l, {point, 2}));
    REQUIRE(requestThrow(l, {point, 0}, std::nullopt, 100));
    REQUIRE(l.pieces()[point].state == 1);
    REQUIRE(requestThrow(l, {point, 1}, std::nullopt, 100));
    REQUIRE(l.pieces()[point].state == 2);
}
