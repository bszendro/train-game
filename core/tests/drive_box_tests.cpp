#include <catch2/catch_test_macros.hpp>

#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/drive_box.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;

// The box is 50 x 14 mm: at TS's (50, -30) it spans x in [25, 75], y in [-37, -23].
TEST_CASE("a point on a switch's drive box, or within the slack, hits that switch") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 200, 0);
    int sw = l.placeAt("TS", 0, 0, 0);
    REQUIRE(driveBoxAt(l, {50, -30}, 3) == sw);
    REQUIRE(driveBoxAt(l, {77.9, -30}, 3) == sw);   // past the end, inside the slack
    REQUIRE(driveBoxAt(l, {50, -20.1}, 3) == sw);   // track side
    REQUIRE(driveBoxAt(l, {22.1, -39.9}, 3) == sw);  // corner
    REQUIRE_FALSE(driveBoxAt(l, {78.1, -30}, 3));
    REQUIRE_FALSE(driveBoxAt(l, {50, -19.9}, 3));
    REQUIRE_FALSE(driveBoxAt(l, {50, -40.1}, 3));
    REQUIRE_FALSE(driveBoxAt(l, {50, 0}, 3));  // the track itself
    REQUIRE_FALSE(driveBoxAt(l, {50, 170}, 3));  // beside a plain piece
}

TEST_CASE("the drive box turns and moves with its placed switch, on either side of it") {
    Layout l(testCatalog());
    int left = l.placeAt("TS", 100, 200, pi / 2);  // local (50, -30) -> world (130, 250)
    int right = l.placeAt("TSm", 500, 200, pi);    // local (50, 30) -> world (450, 170)
    requireNear(driveBoxPose(l, left)->centre, {130, 250});
    requireSameAngle(driveBoxPose(l, left)->angle, pi / 2);
    requireNear(driveBoxPose(l, left)->towardTrack, {-1, 0});
    requireNear(driveBoxPose(l, right)->centre, {450, 170});
    requireNear(driveBoxPose(l, right)->towardTrack, {0, 1});
    REQUIRE(driveBoxAt(l, {130, 277}, 3) == left);      // the long side now runs along y
    REQUIRE_FALSE(driveBoxAt(l, {157, 250}, 3));        // where it would be unrotated
    REQUIRE(driveBoxAt(l, {423, 170}, 3) == right);
    REQUIRE_FALSE(driveBoxAt(l, {450, 230}, 3));        // the unmirrored side
}

namespace {

constexpr double kSpacing = 30;

// S100 -> TS root; S100 on to B. The switch is piece 1.
Layout switchLine() {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAttached("TS");
    l.placeAttached("S100", 0, JointRef{1, 1});
    return l;
}

Locomotive locoAt(const Layout& l, int piece, double s) {
    return Locomotive{*enterAt(l, piece, 0, s), 0};
}

}  // namespace

TEST_CASE("a throw request flips a free switch between B and C") {
    Layout l = switchLine();
    REQUIRE(requestThrow(l, 1, std::nullopt, kSpacing));
    REQUIRE(l.pieces()[1].state == 1);
    REQUIRE(requestThrow(l, 1, locoAt(l, 0, 50), kSpacing));  // the locomotive elsewhere
    REQUIRE(l.pieces()[1].state == 0);
}

TEST_CASE("a throw request is refused while either bogie is on the switch") {
    Layout l = switchLine();
    // Both bogies on it; only the front one (the rear still before it); only the rear one.
    for (const Locomotive& loco : {locoAt(l, 1, 60), locoAt(l, 1, 10), locoAt(l, 2, 10)}) {
        REQUIRE_FALSE(requestThrow(l, 1, loco, kSpacing));
        REQUIRE(l.pieces()[1].state == 0);
    }
}

TEST_CASE("after a trailing entry throws a switch, a request is refused while the rear bogie is on it") {
    Layout l = switchLine();
    l.placeAttached("S100", 0, JointRef{1, 2});  // piece 3, on C
    Locomotive loco{*enterAt(l, 3, 1, 50), 10};  // towards the switch, set to B
    while (loco.front.piece != 0 && loco.speed != 0) step(l, loco, 0.1, kSpacing);
    REQUIRE(loco.front.piece == 0);
    REQUIRE(rearBogie(l, loco.front, kSpacing)->piece == 1);
    REQUIRE_FALSE(requestThrow(l, 1, loco, kSpacing));
    REQUIRE(l.pieces()[1].state == 1);
}

TEST_CASE("a throw request on a plain piece does nothing") {
    Layout l = switchLine();
    REQUIRE_FALSE(requestThrow(l, 0, std::nullopt, kSpacing));
    REQUIRE(l.pieces()[0].state == 0);
}

TEST_CASE("the knob sits toward the track in state B and away from it in state C") {
    Layout l(testCatalog());
    int left = l.placeAt("TS", 0, 0, 0);
    int right = l.placeAt("TSm", 200, 0, 0);
    requireNear(*driveKnob(l, left), {50, -30 + kDriveKnobOffset});
    requireNear(*driveKnob(l, right), {250, 30 - kDriveKnobOffset});
    l.setState(left, 1);
    l.setState(right, 1);
    requireNear(*driveKnob(l, left), {50, -30 - kDriveKnobOffset});
    requireNear(*driveKnob(l, right), {250, 30 + kDriveKnobOffset});
}
