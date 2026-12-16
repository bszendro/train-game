#include <catch2/catch_test_macros.hpp>

#include <numbers>
#include <tuple>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/drive_box.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;

namespace {

constexpr double kHalfLength = kDriveBoxLength / 2;
constexpr double kHalfWidth = kDriveBoxWidth / 2;
constexpr double kSlack = 3;
constexpr double kEps = 0.1;
// How far from the box centre a click still hits, along and across the box.
constexpr double kReachAlong = kHalfLength + kSlack;
constexpr double kReachAcross = kHalfWidth + kSlack;

}  // namespace

// TS's box is centred on (50, -30), its long side along x.
TEST_CASE("a point on a switch's drive box, or within the slack, hits that switch") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 200, 0);
    int sw = l.placeAt("TS", 0, 0, 0);
    const double x = 50, y = -30, in = -kEps, out = kEps;
    REQUIRE(driveBoxAt(l, {x, y}, kSlack) == DriveBoxRef{sw});
    // past the end, in the slack
    REQUIRE(driveBoxAt(l, {x + kReachAlong + in, y}, kSlack) == DriveBoxRef{sw});
    REQUIRE(driveBoxAt(l, {x, y + kReachAcross + in}, kSlack) == DriveBoxRef{sw});  // track side
    // corner
    REQUIRE(driveBoxAt(l, {x - kReachAlong - in, y - kReachAcross - in}, kSlack) ==
            DriveBoxRef{sw});
    REQUIRE_FALSE(driveBoxAt(l, {x + kReachAlong + out, y}, kSlack));
    REQUIRE_FALSE(driveBoxAt(l, {x, y + kReachAcross + out}, kSlack));
    REQUIRE_FALSE(driveBoxAt(l, {x, y - kReachAcross - out}, kSlack));
    REQUIRE_FALSE(driveBoxAt(l, {x, 200 + y}, kSlack));  // beside a plain piece
}

TEST_CASE("the drive box turns and moves with its placed switch, on either side of it") {
    Layout l(testCatalog());
    int left = l.placeAt("TS", 100, 200, pi / 2);  // local (50, -30) -> world (130, 250)
    int right = l.placeAt("TSm", 500, 200, pi);    // local (50, 30) -> world (450, 170)
    requireNear(driveBoxPose(l, DriveBoxRef{left})->centre, {130, 250});
    requireSameAngle(driveBoxPose(l, DriveBoxRef{left})->angle, pi / 2);
    requireNear(driveBoxPose(l, DriveBoxRef{left})->towardTrack, {-1, 0});
    requireNear(driveBoxPose(l, DriveBoxRef{right})->centre, {450, 170});
    requireNear(driveBoxPose(l, DriveBoxRef{right})->towardTrack, {0, 1});
    // long side along y
    REQUIRE(driveBoxAt(l, {130, 250 + kReachAlong - kEps}, kSlack) == DriveBoxRef{left});
    REQUIRE_FALSE(driveBoxAt(l, {130 + kReachAlong - kEps, 250}, kSlack));  // if it were unrotated
    REQUIRE(driveBoxAt(l, {450 - kReachAlong + kEps, 170}, kSlack) == DriveBoxRef{right});
    REQUIRE_FALSE(driveBoxAt(l, {450, 230}, kSlack));  // the unmirrored side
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

TEST_CASE("a throw request throws a free switch from B to C and back") {
    Layout l = switchLine();
    REQUIRE(requestThrow(l, DriveBoxRef{1}, std::nullopt, kSpacing));
    REQUIRE(l.pieces()[1].state == 1);
    // the locomotive elsewhere
    REQUIRE(requestThrow(l, DriveBoxRef{1}, locoAt(l, 0, 50), kSpacing));
    REQUIRE(l.pieces()[1].state == 0);
}

TEST_CASE("a throw request is refused while either bogie is on the switch") {
    Layout l = switchLine();
    // Both bogies on it; only the front one (the rear still before it); only the rear one.
    for (const Locomotive& loco : {locoAt(l, 1, 60), locoAt(l, 1, 10), locoAt(l, 2, 10)}) {
        REQUIRE_FALSE(requestThrow(l, DriveBoxRef{1}, loco, kSpacing));
        REQUIRE(l.pieces()[1].state == 0);
    }
}

TEST_CASE("after a trailing entry, a request is refused while the rear bogie is on the switch") {
    Layout l = switchLine();
    l.placeAttached("S100", 0, JointRef{1, 2});  // piece 3, on C
    Locomotive loco{*enterAt(l, 3, 1, 50), 10};  // towards the switch, which is in state B
    while (loco.front.piece != 0 && loco.speed != 0) step(l, loco, 0.1, kSpacing);
    REQUIRE(loco.front.piece == 0);
    REQUIRE(rearBogie(l, loco.front, kSpacing)->piece == 1);
    REQUIRE_FALSE(requestThrow(l, DriveBoxRef{1}, loco, kSpacing));
    REQUIRE(l.pieces()[1].state == 0);
}

TEST_CASE("a throw request on a plain piece does nothing") {
    Layout l = switchLine();
    REQUIRE_FALSE(requestThrow(l, DriveBoxRef{0}, std::nullopt, kSpacing));
    REQUIRE(l.pieces()[0].state == 0);
}

TEST_CASE("the knob sits toward the track in state B and away from it in state C") {
    Layout l(testCatalog());
    int left = l.placeAt("TS", 0, 0, 0);
    int right = l.placeAt("TSm", 200, 0, 0);
    requireNear(*driveKnob(l, DriveBoxRef{left}), {50, -30 + kDriveKnobOffset});
    requireNear(*driveKnob(l, DriveBoxRef{right}), {250, 30 - kDriveKnobOffset});
    l.setState(left, 1);
    l.setState(right, 1);
    requireNear(*driveKnob(l, DriveBoxRef{left}), {50, -30 - kDriveKnobOffset});
    requireNear(*driveKnob(l, DriveBoxRef{right}), {250, 30 + kDriveKnobOffset});
}

// TW's left box (selects state 1) is centred on (50, 30), its right box (state 2) on (50, -30).
TEST_CASE("each of a switch's drive boxes is hit on its own") {
    Layout l(testCatalog());
    const int tw = l.placeAt("TW", 0, 0, 0);
    REQUIRE(driveBoxAt(l, {50, 30}, kSlack) == DriveBoxRef{tw, 0});
    REQUIRE(driveBoxAt(l, {50, -30}, kSlack) == DriveBoxRef{tw, 1});
    requireNear(driveBoxPose(l, DriveBoxRef{tw, 0})->centre, {50, 30});
    requireNear(driveBoxPose(l, DriveBoxRef{tw, 1})->centre, {50, -30});
    REQUIRE_FALSE(driveBoxPose(l, DriveBoxRef{tw, 2}));
}

TEST_CASE("a click on a box selects its state, or goes back to 0 if that state is set") {
    Layout l(testCatalog());
    const int tw = l.placeAt("TW", 0, 0, 0);
    // {box, state before, state after}
    for (const auto& [box, before, after] : {std::tuple{0, 0, 1}, std::tuple{0, 1, 0},
                                             std::tuple{0, 2, 1}, std::tuple{1, 0, 2},
                                             std::tuple{1, 2, 0}, std::tuple{1, 1, 2}}) {
        l.setState(tw, before);
        REQUIRE(requestThrow(l, DriveBoxRef{tw, box}, std::nullopt, kSpacing));
        REQUIRE(l.pieces()[tw].state == after);
    }
}

TEST_CASE("both boxes of a switch are refused while a bogie is on it") {
    Layout l(testCatalog());
    l.placeAt("TW", 0, 0, 0);
    for (int box : {0, 1}) {
        REQUIRE_FALSE(requestThrow(l, DriveBoxRef{0, box}, locoAt(l, 0, 60), kSpacing));
    }
    REQUIRE(l.pieces()[0].state == 0);
}

TEST_CASE("a box's knob is away from the track only while its own state is set") {
    Layout l(testCatalog());
    const int tw = l.placeAt("TW", 0, 0, 0);
    const double toward = 30 - kDriveKnobOffset, away = 30 + kDriveKnobOffset;
    // {state, distance of the left knob and of the right knob from the straight}
    for (const auto& [state, left, right] : {std::tuple{0, toward, toward},
                                             std::tuple{1, away, toward},
                                             std::tuple{2, toward, away}}) {
        l.setState(tw, state);
        requireNear(*driveKnob(l, DriveBoxRef{tw, 0}), {50, left});
        requireNear(*driveKnob(l, DriveBoxRef{tw, 1}), {50, -right});
    }
}

TEST_CASE("every drive box of a layout is listed, in piece order then box order") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    const int tw = l.placeAt("TW", 200, 0, 0);
    const int ts = l.placeAt("TS", 400, 0, 0);
    REQUIRE(driveBoxRefs(l) == std::vector<DriveBoxRef>{DriveBoxRef{tw, 0}, DriveBoxRef{tw, 1},
                                                        DriveBoxRef{ts, 0}});
}
