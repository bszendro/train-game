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

TEST_CASE("the 6170 is a left switch: 200 mm straight to B, a 6138 to C") {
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
TEST_CASE("a standard switch's drive box is away from its branch, with the knob toward it in B") {
    for (const auto& [type, side] : {std::pair{"6170", -1.0}, std::pair{"6171", 1.0}}) {
        Layout l(fleischmannCatalog());
        const int sw = l.placeAt(type, 0, 0, 0);
        const auto box = driveBoxPose(l, DriveBoxRef{sw});
        REQUIRE(box);
        requireNear(box->centre, {60, side * 37});
        requireSameAngle(box->angle, 0);
        requireNear(box->towardTrack, {0, -side});
        requireNear(*driveKnob(l, DriveBoxRef{sw}), {60, side * (37 - kDriveKnobOffset)});
        l.setState(sw, 1);
        requireNear(*driveKnob(l, DriveBoxRef{sw}), {60, side * (37 + kDriveKnobOffset)});
    }
}

TEST_CASE("the 6157 is a three-way switch: straight to B, a 6138 left to C and right to D") {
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
    const int sw = l.placeAt("6157", 0, 0, 0);
    requireNear(driveBoxPose(l, DriveBoxRef{sw, 0})->centre, {60, 37});
    requireNear(driveBoxPose(l, DriveBoxRef{sw, 0})->towardTrack, {0, -1});
    requireNear(driveBoxPose(l, DriveBoxRef{sw, 1})->centre, {60, -37});
    requireNear(driveBoxPose(l, DriveBoxRef{sw, 1})->towardTrack, {0, 1});
    REQUIRE_FALSE(driveBoxPose(l, DriveBoxRef{sw, 2}));
    REQUIRE(requestThrow(l, DriveBoxRef{sw, 0}, std::nullopt, 100));
    REQUIRE(l.pieces()[sw].state == 1);
    REQUIRE(requestThrow(l, DriveBoxRef{sw, 1}, std::nullopt, 100));
    REQUIRE(l.pieces()[sw].state == 2);
}

// Joints and crossing paths from the spec: C and D are 105 mm from the centre (100, 0) at 18
// degrees. The slip A -> D is an arc of radius 100 / tan 9 and a 5 mm straight, which closes on D.
TEST_CASE("the 6164 is a double slip: two crossing paths and two slip paths") {
    const PieceType t = fleischmannCatalog().at("6164");
    constexpr Vec2 kC{0.13906582805086, -32.44678422031};
    constexpr Vec2 kD{199.86093417194914, 32.44678422031};
    constexpr double kRadius = 631.37515146750431;
    REQUIRE(t.joints.size() == 4);
    requireJoint(t.joints[0], {0, 0}, kPi);
    requireJoint(t.joints[1], {200, 0}, 0);
    requireJoint(t.joints[2], kC, kPi + k18);
    requireJoint(t.joints[3], kD, k18);
    requirePath(t, 0, 1, 200);
    requirePath(t, 2, 3, 210);
    requireNear(t.paths.at({2, 3}).pointAt(0.5), {100, 0});
    requirePath(t, 0, 3, kRadius * k18 + 5);
    requirePath(t, 2, 1, kRadius * k18 + 5);

    const Path& ad = t.paths.at({0, 3});
    REQUIRE(ad.segments.size() == 2);
    REQUIRE(ad.segments[0].kind == Segment::Kind::Arc);
    REQUIRE_THAT(ad.segments[0].radius, WithinAbs(kRadius, kTolerance));
    REQUIRE(ad.segments[1].kind == Segment::Kind::Line);
    REQUIRE_THAT(ad.segments[1].length(), WithinAbs(5, kTolerance));
    const Path& cb = t.paths.at({2, 1});
    REQUIRE(cb.segments.size() == 2);
    REQUIRE(cb.segments[0].kind == Segment::Kind::Line);
    REQUIRE(cb.segments[1].kind == Segment::Kind::Arc);

    // C -> B is A -> D reflected through the centre, and no path has a kink or a gap.
    for (double f : {0.0, 0.25, 0.5, 0.75, 1.0}) {
        const Vec2 p = ad.pointAt(f), q = cb.pointAt(1 - f);
        requireNear(q, {200 - p.x, -p.y});
    }
    for (const auto& [key, path] : t.paths) {
        for (size_t i = 1; i < path.segments.size(); ++i) {
            requireNear(path.segments[i - 1].pointAt(1), path.segments[i].pointAt(0));
            requireSameAngle(path.segments[i - 1].headingAt(1), path.segments[i].headingAt(0));
        }
    }
}

// State 0 is the crossing (A <-> B, C <-> D), state 1 the branch-off (A <-> D, C <-> B).
TEST_CASE("a bogie entering the 6164 takes the state's path from every joint and throws nothing") {
    constexpr int kExits[2][4] = {{1, 0, 3, 2}, {3, 2, 1, 0}};
    for (int state : {0, 1}) {
        for (int entry = 0; entry < 4; ++entry) {
            Layout l(fleischmannCatalog());
            const int slip = l.placeAt("6164", 0, 0, 0, state);
            const int before = l.placeAttached("6101", 1, JointRef{slip, entry});
            const int exit = kExits[state][entry];
            const int after = l.placeAttached("6101", 0, JointRef{slip, exit});
            // From the far end of the 6101 before, 100 mm into the slip and on into the one after.
            const auto inside = walk(l, {before, 0, 1, 0}, 300);
            REQUIRE(inside);
            REQUIRE(inside->piece == slip);
            REQUIRE(inside->entry == entry);
            REQUIRE(inside->exit == exit);
            const auto beyond = walk(l, *inside, 150);
            REQUIRE(beyond);
            REQUIRE(beyond->piece == after);
            REQUIRE(l.pieces()[slip].state == state);
        }
    }
}

TEST_CASE("the 6164's drive box is at the middle on the D side and each click flips the state") {
    Layout l(fleischmannCatalog());
    const int slip = l.placeAt("6164", 0, 0, 0);
    const int before = l.placeAttached("6101", 1, JointRef{slip, 0});
    l.placeAttached("6101", 0, JointRef{slip, 3});  // D: where A leads once thrown
    const auto box = driveBoxPose(l, DriveBoxRef{slip});
    REQUIRE(box);
    requireNear(box->centre, {100, 40});
    requireSameAngle(box->angle, 0);
    requireNear(box->towardTrack, {0, -1});
    REQUIRE_FALSE(driveBoxPose(l, DriveBoxRef{slip, 1}));
    // Crossing: toward the track.
    requireNear(*driveKnob(l, DriveBoxRef{slip}), {100, 40 - kDriveKnobOffset});
    REQUIRE(requestThrow(l, DriveBoxRef{slip}, std::nullopt, 100));
    REQUIRE(l.pieces()[slip].state == 1);
    requireNear(*driveKnob(l, DriveBoxRef{slip}), {100, 40 + kDriveKnobOffset});

    // Refused with either bogie on it: the front just in, then the rear still in.
    for (double front : {250.0, 450.0}) {
        const Locomotive loco{*walk(l, {before, 0, 1, 0}, front), 0};
        REQUIRE_FALSE(requestThrow(l, DriveBoxRef{slip}, loco, 100));
        REQUIRE(l.pieces()[slip].state == 1);
    }
    REQUIRE(requestThrow(l, DriveBoxRef{slip}, std::nullopt, 100));
    REQUIRE(l.pieces()[slip].state == 0);
}

TEST_CASE("the switch dump calls the 6164's states crossing and branch") {
    Layout l(fleischmannCatalog());
    l.placeAt("6164", 0, 0, 0, 0, "slip");
    l.placeAt("6164", 0, 500, 0, 1);
    REQUIRE(describeSwitches(l) == "switch_slip=crossing\nswitch_1=branch\n");
}
