#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/locomotive.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;
constexpr double kSpacing = 100;  // a test parameter, not the game's constant

namespace {

Layout lone() {
    Layout l(testCatalog());
    l.placeAt("S100", 10, 20, 0);
    return l;
}

// S100 -> S100 -> S100, along +x from the origin.
Layout chain() {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAttached("S100");
    l.placeAttached("S100");
    return l;
}

Layout circle() {
    Layout l(testCatalog());
    int first = l.placeAt("C90", 0, 0, 0);
    int last = first;
    for (int i = 0; i < 3; ++i) last = l.placeAttached("C90");
    l.connect({last, 1}, {first, 0});
    return l;
}

void requireAt(const std::optional<BogiePos>& p, int piece, int entry, int exit, double s) {
    REQUIRE(p.has_value());
    REQUIRE(p->piece == piece);
    REQUIRE(p->entry == entry);
    REQUIRE(p->exit == exit);
    REQUIRE_THAT(p->s, Catch::Matchers::WithinAbs(s, kTolerance));
}

}  // namespace

TEST_CASE("pose on a line, entering by A and by B") {
    Layout l = lone();
    Pose a = poseAt(l, *enterAt(l, 0, 0, 30));
    requireNear(a.pos, {40, 20});
    requireSameAngle(a.heading, 0);
    Pose b = poseAt(l, *enterAt(l, 0, 1, 30));  // runs B -> A: s from B
    requireNear(b.pos, {80, 20});
    requireSameAngle(b.heading, pi);
}

TEST_CASE("pose on an arc at the midpoint, from either entry") {
    Layout l(testCatalog());
    l.placeAt("C90", 0, 0, 0);
    const double h = 100 * std::sin(pi / 4);
    Pose a = poseAt(l, *enterAt(l, 0, 0, 100 * pi / 4));
    requireNear(a.pos, {h, 100 - 100 * std::cos(pi / 4)});
    requireSameAngle(a.heading, pi / 4);
    Pose b = poseAt(l, *enterAt(l, 0, 1, 100 * pi / 4));
    requireNear(b.pos, {h, 100 - 100 * std::cos(pi / 4)});
    requireSameAngle(b.heading, pi / 4 + pi);
}

TEST_CASE("pose of a rotated piece") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, pi / 2);
    Pose p = poseAt(l, *enterAt(l, 0, 0, 25));
    requireNear(p.pos, {0, 25});
    requireSameAngle(p.heading, pi / 2);
}

TEST_CASE("enterAt rejects bad pieces, entries, dead ends and distances") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAt("SW", 0, 0, 0, 1);  // state 1: can't enter at B
    REQUIRE_FALSE(enterAt(l, 5, 0, 0));
    REQUIRE_FALSE(enterAt(l, 0, 7, 0));
    REQUIRE_FALSE(enterAt(l, 1, 1, 0));
    REQUIRE_FALSE(enterAt(l, 0, 0, -1));
    REQUIRE_FALSE(enterAt(l, 0, 0, 100.5));
    requireAt(enterAt(l, 0, 0, 100), 0, 0, 1, 100);
    requireAt(enterAt(l, 1, 0, 5), 1, 0, 2, 5);  // state 1 routes A -> C
}

TEST_CASE("walk forward inside a piece and across joints") {
    Layout l = chain();
    requireAt(walk(l, {0, 0, 1, 10}, 50), 0, 0, 1, 60);
    requireAt(walk(l, {0, 0, 1, 80}, 50), 1, 0, 1, 30);
    requireAt(walk(l, {0, 0, 1, 50}, 250), 2, 0, 1, 100);  // several pieces in one step
    requireAt(walk(l, {0, 0, 1, 50}, 150), 1, 0, 1, 100);  // lands exactly on a piece end
}

TEST_CASE("walk backward lands at (X, J, length - remainder)") {
    Layout l = chain();
    requireAt(walk(l, {1, 0, 1, 30}, -50), 0, 0, 1, 80);
    requireAt(walk(l, {2, 0, 1, 10}, -150), 0, 0, 1, 60);
    requireAt(walk(l, {1, 0, 1, 50}, -50), 1, 0, 1, 0);  // exactly s = 0 stays
}

TEST_CASE("walk starting on a B -> A path, forward and backward") {
    Layout l = chain();
    // Forward leaves through A into piece 0, entered at its B and running B -> A.
    requireAt(walk(l, {1, 1, 0, 30}, 90), 0, 1, 0, 20);
    requireAt(walk(l, {1, 1, 0, 30}, 10), 1, 1, 0, 40);
    // Backward leaves through B into piece 2, entered at its A, landing at (X, J) = (B, A).
    requireAt(walk(l, {1, 1, 0, 10}, -30), 2, 1, 0, 80);
}

TEST_CASE("walk backward through the entry joint off the track") {
    Layout l = lone();
    REQUIRE_FALSE(walk(l, {0, 1, 0, 30}, -80));  // B -> A, backing out through B
}

TEST_CASE("step backing off the track through the entry joint reverts and stops") {
    Layout l = lone();
    Locomotive loco{{0, 0, 1, 5}, -300};
    step(l, loco, 0.1, 0);
    requireAt(loco.front, 0, 0, 1, 5);
    REQUIRE(loco.speed == 0);
}

namespace {
// A piece with no length: both joints at its origin.
Catalog zeroCatalog() {
    Catalog c = testCatalog();
    PieceType z;
    z.id = "Z";
    z.joints = {{{0, 0}, pi}, {{0, 0}, 0}};
    z.addPath(0, 1, Path::line({0, 0}, {0, 0}));
    z.states = {State{{1, 0}}};
    c[z.id] = z;
    return c;
}
}  // namespace

TEST_CASE("a zero-length piece in a chain is passed through") {
    Layout l(zeroCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAttached("Z");
    l.placeAttached("S100");
    requireAt(walk(l, {0, 0, 1, 80}, 50), 2, 0, 1, 30);
    requireAt(walk(l, {2, 0, 1, 20}, -50), 0, 0, 1, 70);
}

TEST_CASE("walking round a loop of zero-length pieces terminates off the track") {
    Layout l(zeroCatalog());
    int z = l.placeAt("Z", 0, 0, 0);
    l.connect({z, 1}, {z, 0});
    REQUIRE_FALSE(walk(l, {z, 0, 1, 0}, 10));
    REQUIRE_FALSE(walk(l, {z, 0, 1, 0}, -10));
}

TEST_CASE("walk backward through a switch uses the reverse path") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);                              // 0
    l.placeAttached("SW", 0, std::nullopt, 1);               // 1: state 1, A -> C, B can't be entered
    // Backward from the SW's A leaves through joint A back into S100 entering at B.
    auto p = walk(l, *enterAt(l, 1, 0, 10), -30);
    requireAt(p, 0, 0, 1, 80);
    // Forward through SW state 1 follows A -> C.
    requireAt(walk(l, {0, 0, 1, 90}, 20), 1, 0, 2, 10);
}

TEST_CASE("forward d then backward d returns to the start, across joints too") {
    Layout l = circle();
    BogiePos start = *enterAt(l, 0, 0, 40);
    for (double d : {10.0, 120.0, 300.0, 500.0}) {
        auto there = walk(l, start, d);
        REQUIRE(there);
        auto back = walk(l, *there, -d);
        REQUIRE(back);
        Pose a = poseAt(l, start), b = poseAt(l, *back);
        requireNear(b.pos, a.pos);
        requireSameAngle(b.heading, a.heading);
    }
}

TEST_CASE("a full lap of a closed loop returns to the start") {
    Layout l = circle();
    BogiePos start = *enterAt(l, 0, 0, 40);
    auto end = walk(l, start, 4 * 100 * pi / 2);
    REQUIRE(end);
    requireNear(poseAt(l, *end).pos, poseAt(l, start).pos);
    requireSameAngle(poseAt(l, *end).heading, poseAt(l, start).heading);
}

TEST_CASE("off the track: leaving through an unconnected joint") {
    Layout l = lone();
    REQUIRE_FALSE(walk(l, {0, 0, 1, 50}, 60));
    REQUIRE_FALSE(walk(l, {0, 0, 1, 50}, -60));
    REQUIRE(walk(l, {0, 0, 1, 50}, 50));  // exactly at the end is still on the track
}

TEST_CASE("off the track: entering through a can't-enter route") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    int sw = l.placeAt("SW", 100, 0, 0, 1);  // state 1 can't be entered at B
    l.connect({0, 1}, {sw, 1});
    REQUIRE_FALSE(walk(l, {0, 0, 1, 50}, 60));
}

TEST_CASE("rear bogie is the front walked back by the spacing") {
    Layout l = chain();
    requireAt(rearBogie(l, {1, 0, 1, 30}, kSpacing), 0, 0, 1, 30);
    requireAt(rearBogie(l, {0, 0, 1, 150 - 100}, 40), 0, 0, 1, 10);
    REQUIRE_FALSE(rearBogie(l, {0, 0, 1, 50}, kSpacing));  // chain start is a free end
}

TEST_CASE("rear bogie on an arc is a chord shorter than the spacing") {
    Layout l = circle();
    BogiePos front = *enterAt(l, 0, 0, 150);
    auto rear = rearBogie(l, front, kSpacing);
    REQUIRE(rear);
    Vec2 f = poseAt(l, front).pos, r = poseAt(l, *rear).pos;
    double chord = std::hypot(f.x - r.x, f.y - r.y);
    const double radius = testCatalog().at("C90").paths.at({0, 1}).segments.front().radius;
    REQUIRE(chord < kSpacing);
    // Front at s = 150 and rear at s = 50: 100 mm of arc is 100 / radius radians.
    REQUIRE_THAT(chord, Catch::Matchers::WithinAbs(2 * radius * std::sin(kSpacing / radius / 2), kTolerance));
}

TEST_CASE("body pose is the midpoint, heading rear to front") {
    Pose b = bodyPose({0, 0}, {0, 100});
    requireNear(b.pos, {0, 50});
    requireSameAngle(b.heading, pi / 2);
    // On an arc: bogies at 0 and 90 degrees round a circle of r = 100.
    Pose c = bodyPose({0, 0}, {100, 100});
    requireNear(c.pos, {50, 50});
    requireSameAngle(c.heading, pi / 4);
}

TEST_CASE("heading is not flipped by backing") {
    Layout l = chain();
    BogiePos p = *walk(l, {2, 0, 1, 10}, -150);
    requireSameAngle(poseAt(l, p).heading, 0);
}

TEST_CASE("step moves speed * dt, clamped to 0.1 s") {
    Layout l = circle();
    Locomotive a{*enterAt(l, 0, 0, 100), 200};
    Locomotive b = a;
    step(l, a, 0.5, kSpacing);
    step(l, b, 0.1, kSpacing);
    requireNear(poseAt(l, a.front).pos, poseAt(l, b.front).pos);
    Layout l2 = circle();
    Locomotive c{*enterAt(l2, 0, 0, 10), 200};
    step(l2, c, 0.05, kSpacing);
    requireAt(c.front, 0, 0, 1, 20);
}

TEST_CASE("N small steps equal one step of N * dt, across joints too") {
    Layout l = circle();
    Locomotive a{*enterAt(l, 0, 0, 150), 300};
    Locomotive b = a;
    for (int i = 0; i < 5; ++i) step(l, a, 0.02, kSpacing);
    step(l, b, 0.1, kSpacing);
    requireNear(poseAt(l, a.front).pos, poseAt(l, b.front).pos);
    REQUIRE(a.front.piece == b.front.piece);
}

TEST_CASE("negative speed backs up and zero speed stays") {
    Layout l = chain();
    Locomotive loco{{2, 0, 1, 10}, -300};
    step(l, loco, 0.1, 0);  // 30 mm back
    requireAt(loco.front, 1, 0, 1, 80);
    loco.speed = 0;
    step(l, loco, 0.1, 0);
    requireAt(loco.front, 1, 0, 1, 80);
}

TEST_CASE("front off the track reverts the front bogie and stops") {
    Layout l = lone();
    Locomotive loco{{0, 0, 1, 95}, 300};
    step(l, loco, 0.1, 0);
    requireAt(loco.front, 0, 0, 1, 95);
    REQUIRE(loco.speed == 0);
}

TEST_CASE("rear bogie alone off the track reverts and stops when backing toward a free end") {
    Layout l = chain();
    // Front on piece 1 at s = 5 (rear at piece 0, s = 5), backing 30 mm: the front would be on
    // piece 0 at s = 75 but the rear at -25, off the free end.
    Locomotive loco{{1, 0, 1, 5}, -300};
    step(l, loco, 0.1, 100);
    requireAt(loco.front, 1, 0, 1, 5);
    REQUIRE(loco.speed == 0);
}

TEST_CASE("describe lists the front bogie and the rear bogie as dump lines") {
    Layout l = chain();
    Locomotive loco{*enterAt(l, 1, 0, 40), 300};
    REQUIRE(describe(l, loco, kSpacing) ==
            "loco_piece=1\n"
            "loco_entry=A\n"
            "loco_exit=B\n"
            "loco_s=40.000\n"
            "loco_x=140.000\n"
            "loco_y=0.000\n"
            "loco_heading_deg=0.000\n"
            "loco_speed=300.000\n"
            "rear_x=40.000\n"
            "rear_y=0.000\n");
}

TEST_CASE("describe names the piece id when it has one and omits the rear when off the track") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, pi / 2, 0, "first");
    Locomotive loco{*enterAt(l, 0, 0, 50), 0};
    REQUIRE(describe(l, loco, kSpacing) ==
            "loco_piece=0\n"
            "loco_piece_id=first\n"
            "loco_entry=A\n"
            "loco_exit=B\n"
            "loco_s=50.000\n"
            "loco_x=0.000\n"
            "loco_y=50.000\n"
            "loco_heading_deg=90.000\n"
            "loco_speed=0.000\n");
}

TEST_CASE("routeOf gives the exit joint for the piece's state, kDeadEnd where it can't be entered") {
    Layout l(testCatalog());
    l.placeAt("SW", 0, 0, 0, 0);
    l.placeAt("SW", 500, 0, 0, 1);
    REQUIRE(routeOf(l, 0, 0) == 1);
    REQUIRE(routeOf(l, 1, 0) == 2);
    REQUIRE(routeOf(l, 1, 1) == kDeadEnd);
    REQUIRE(routeOf(l, 1, 7) == kDeadEnd);
}

TEST_CASE("a bogie walks across a two-segment path forward and backward") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);    // 0
    l.placeAttached("LC");         // 1: from (100, 0), line to (150, 0), arc to (250, 100)
    l.placeAttached("S100");       // 2: from (250, 100) towards +y
    const double lc = 50 + 100 * pi / 2;
    // Forward: over the piece joint, the segment boundary and out of the far end.
    auto onLine = walk(l, {0, 0, 1, 90}, 30);
    requireAt(onLine, 1, 0, 1, 20);
    requireNear(poseAt(l, *onLine).pos, {120, 0});
    requireSameAngle(poseAt(l, *onLine).heading, 0);
    auto onArc = walk(l, *onLine, 30 + 100 * pi / 4);
    requireAt(onArc, 1, 0, 1, 50 + 100 * pi / 4);
    const double h = 100 * std::sin(pi / 4);
    requireNear(poseAt(l, *onArc).pos, {150 + h, 100 - h});
    requireSameAngle(poseAt(l, *onArc).heading, pi / 4);
    requireAt(walk(l, *onArc, 100 * pi / 4 + 10), 2, 0, 1, 10);
    // Backward: in from the far piece, over both boundaries.
    requireAt(walk(l, {2, 0, 1, 10}, -20), 1, 0, 1, lc - 10);
    auto back = walk(l, *onArc, -(100 * pi / 4 + 30));
    requireAt(back, 1, 0, 1, 20);
    requireNear(poseAt(l, *back).pos, {120, 0});
    requireAt(walk(l, *back, -30), 0, 0, 1, 90);
    // Travelled the other way (B -> A), the arc comes first.
    Pose reverse = poseAt(l, *enterAt(l, 1, 1, lc - 20));
    requireNear(reverse.pos, {120, 0});
    requireSameAngle(reverse.heading, pi);
}

namespace {

// A TS switch in `state` between S100s: one on its root A, one on each branch B and C.
Layout switchWithStubs(int state) {
    Layout l(testCatalog());
    int sw = l.placeAt("TS", 0, 0, 0, state);
    l.placeAttached("S100", 1, JointRef{sw, 0});  // piece 1, its B on the root
    l.placeAttached("S100", 0, JointRef{sw, 1});  // piece 2
    l.placeAttached("S100", 0, JointRef{sw, 2});  // piece 3
    return l;
}

}  // namespace

TEST_CASE("a facing entry into a switch follows its current state") {
    // From the root stub (A -> B, towards the switch), 30 mm into the switch.
    requireAt(walk(switchWithStubs(0), {1, 0, 1, 90}, 40), 0, 0, 1, 30);
    requireAt(walk(switchWithStubs(1), {1, 0, 1, 90}, 40), 0, 0, 2, 30);
}

TEST_CASE("an entry from either branch of a switch leads to the root in either state") {
    for (int state : {0, 1}) {
        Layout l = switchWithStubs(state);
        requireAt(walk(l, {2, 1, 0, 90}, 40), 0, 1, 0, 30);
        requireAt(walk(l, {3, 1, 0, 90}, 40), 0, 2, 0, 30);
    }
}

TEST_CASE("a trailing entry from the branch the switch does not lead to throws it") {
    Layout l = switchWithStubs(0);  // in state B
    Locomotive loco{{3, 1, 0, 90}, 300};  // on C's stub, heading for the switch
    step(l, loco, 0.1, 50);
    requireAt(loco.front, 0, 2, 0, 20);
    REQUIRE(l.pieces()[0].state == 1);
}

TEST_CASE("backing up, the leading rear bogie throws the switch by a trailing entry") {
    Layout l = switchWithStubs(0);  // in state B
    // On C's stub facing away from the switch: the rear bogie is 10 mm from it, the front 60.
    Locomotive loco{{3, 0, 1, 60}, -300};
    step(l, loco, 0.1, 50);
    requireAt(loco.front, 3, 0, 1, 30);  // the front hasn't reached the switch
    REQUIRE(l.pieces()[0].state == 1);
}

TEST_CASE("a trailing entry from the branch the switch already leads to changes nothing") {
    Layout l = switchWithStubs(1);  // in state C
    Locomotive loco{{3, 1, 0, 90}, 300};
    step(l, loco, 0.1, 50);
    requireAt(loco.front, 0, 2, 0, 20);
    REQUIRE(l.pieces()[0].state == 1);
}

TEST_CASE("a facing entry never throws a switch, driving forward or backing up") {
    for (int state : {0, 1}) {
        Layout l = switchWithStubs(state);
        Locomotive forward{{1, 0, 1, 90}, 300};  // on the root's stub, heading for the switch
        step(l, forward, 0.1, 50);
        requireAt(forward.front, 0, 0, state == 0 ? 1 : 2, 20);
        REQUIRE(l.pieces()[0].state == state);
        // Facing away from the switch on the same stub, the rear bogie leading into the root.
        Locomotive backing{{1, 1, 0, 60}, -300};
        step(l, backing, 0.1, 50);
        requireAt(backing.front, 1, 1, 0, 30);
        REQUIRE(l.pieces()[0].state == state);
    }
}

TEST_CASE("the following bogie takes the same path through a switch the leading one threw") {
    // From C's stub to the root's stub, forward and backing up.
    for (double speed : {300.0, -300.0}) {
        Layout l = switchWithStubs(0);
        Locomotive loco = speed > 0 ? Locomotive{{3, 1, 0, 90}, speed}
                                    : Locomotive{{3, 0, 1, 60}, speed};
        // 150 mm on, the leading bogie is past the switch or deep in it, the following one in it.
        for (int i = 0; i < 5; ++i) step(l, loco, 0.1, 50);
        auto rear = rearBogie(l, loco.front, 50);
        REQUIRE(rear);
        const BogiePos& follower = speed > 0 ? *rear : loco.front;
        REQUIRE(follower.piece == 0);
        REQUIRE((speed > 0 ? follower.entry : follower.exit) == 2);  // on the A-C path
        REQUIRE(l.pieces()[0].state == 1);
    }
}

TEST_CASE("walking and finding the rear bogie never throw a switch") {
    Layout l = switchWithStubs(0);  // in state B
    REQUIRE(walk(l, {3, 1, 0, 90}, 40));      // a trailing entry from C
    REQUIRE(rearBogie(l, {3, 0, 1, 20}, 50));  // found by walking back into the switch from C
    REQUIRE(l.pieces()[0].state == 0);
    // Front on the root's stub, rear in the switch: walking back into the root follows the state.
    requireAt(rearBogie(l, {1, 1, 0, 20}, 50), 0, 1, 0, 70);
    REQUIRE(l.pieces()[0].state == 0);
}

TEST_CASE("a bogie already on a switch keeps its path when the switch is thrown") {
    Layout l = switchWithStubs(1);
    Locomotive loco{{0, 0, 2, 60}, 300};  // both bogies on the switch, on A -> C
    l.setState(0, 0);
    step(l, loco, 0.1, 50);
    requireAt(loco.front, 0, 0, 2, 90);
    requireAt(rearBogie(l, loco.front, 50), 0, 0, 2, 40);
}

TEST_CASE("a step that runs off the track throws no switch") {
    Layout l(testCatalog());
    int sw = l.placeAt("TS", 0, 0, 0, 0);
    l.placeAttached("S100", 0, JointRef{sw, 2});  // only C is connected: A is a free end
    Locomotive loco{{1, 1, 0, 2}, 3000};  // 2 + 300 mm runs through the switch and off its root
    step(l, loco, 0.1, 0);
    requireAt(loco.front, 1, 1, 0, 2);
    REQUIRE(loco.speed == 0);
    REQUIRE(l.pieces()[0].state == 0);
}

TEST_CASE("a locomotive running onto a buffer stop stops with its front bogie short of the joint") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAttached("BS");  // its joint at (100, 0)
    Locomotive loco{{0, 0, 1, 80}, 300};
    for (int i = 0; i < 60; ++i) step(l, loco, 1.0 / 60, 50);
    REQUIRE(loco.speed == 0);
    requireAt(loco.front, 0, 0, 1, 100);  // 80 + 4 * 5 mm: exactly at the joint
    REQUIRE_FALSE(walk(l, loco.front, 1));
    REQUIRE_FALSE(enterAt(l, 1, 0, 0));
}

TEST_CASE("a locomotive backing onto a buffer stop stops when its rear bogie reaches it") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAttached("BS", 0, JointRef{0, 0});  // behind the chain's start
    Locomotive loco{{0, 0, 1, 70}, -300};      // rear bogie 20 mm from the joint
    for (int i = 0; i < 60; ++i) step(l, loco, 1.0 / 60, 50);
    REQUIRE(loco.speed == 0);
    requireAt(loco.front, 0, 0, 1, 50);
}
