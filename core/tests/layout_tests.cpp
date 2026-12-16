#include <catch2/catch_test_macros.hpp>

#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/layout.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;

TEST_CASE("placeAt puts joint A at the pose") {
    Layout l(testCatalog());
    int p = l.placeAt("S100", 10, 20, pi / 2);
    JointPose a = l.jointPose({p, 0});
    requireNear(a.pos, {10, 20});
    requireSameAngle(a.angle, 3 * pi / 2);  // outward = local pi, rotated by 90 degrees
    JointPose b = l.jointPose({p, 1});
    requireNear(b.pos, {10, 120});
    requireSameAngle(b.angle, pi / 2);
}

TEST_CASE("attach by A to B continues straight, with the connection made both ways") {
    Layout l(testCatalog());
    int a = l.placeAt("S100", 0, 0, 0);
    int b = l.placeAttached("S100");
    requireNear(l.jointPose({b, 0}).pos, {100, 0});
    requireNear(l.jointPose({b, 1}).pos, {200, 0});
    requireSameAngle(l.jointPose({b, 1}).angle, 0);
    REQUIRE(l.pieces()[a].connections[1] == JointRef{b, 0});
    REQUIRE(l.pieces()[b].connections[0] == JointRef{a, 1});
}

TEST_CASE("a curve attached by A turns left, attached by B turns right") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    int left = l.placeAttached("C90");
    requireNear(l.jointPose({left, 1}).pos, {200, 100});
    requireSameAngle(l.jointPose({left, 1}).angle, pi / 2);

    Layout r(testCatalog());
    r.placeAt("S100", 0, 0, 0);
    int right = r.placeAttached("C90", 1);
    requireNear(r.jointPose({right, 1}).pos, {100, 0});  // B sits on the target
    requireNear(r.jointPose({right, 0}).pos, {200, -100});
    requireSameAngle(r.jointPose({right, 0}).angle, -pi / 2);
}

TEST_CASE("attach with an explicit target joint on an earlier piece") {
    Layout l(testCatalog());
    int first = l.placeAt("S100", 0, 0, 0);
    l.placeAttached("S100");
    int branch = l.placeAttached("C90", 0, JointRef{first, 0});
    requireNear(l.jointPose({branch, 0}).pos, {0, 0});
    requireSameAngle(l.jointPose({branch, 0}).angle, 0);  // opposite of the target's outward pi
    REQUIRE(l.pieces()[first].connections[0] == JointRef{branch, 0});
}

TEST_CASE("default target is the previous piece's first free joint in letter order") {
    Layout l(testCatalog());
    l.placeAt("SW", 0, 0, 0);
    int a = l.placeAttached("S100");  // SW was placed by pose: its A is skipped, B is taken
    REQUIRE(l.pieces()[0].connections[1] == JointRef{a, 0});
    // previous piece is now S100, whose joint A is taken, so B is the first free one
    int b = l.placeAttached("S100");
    REQUIRE(l.pieces()[a].connections[1] == JointRef{b, 0});
}

TEST_CASE("attach fails when there is no previous piece or no free joint") {
    Layout l(testCatalog());
    REQUIRE_THROWS_AS(l.placeAttached("S100"), LayoutError);
    int a = l.placeAt("S100", 0, 0, 0);
    int b = l.placeAt("S100", 500, 0, 0);
    l.connect({a, 0}, {b, 0});
    l.connect({a, 1}, {b, 1});
    REQUIRE_THROWS_AS(l.placeAttached("S100", 0, std::nullopt), LayoutError);
}

TEST_CASE("connect is mutual and refuses a joint connected twice") {
    Layout l(testCatalog());
    int a = l.placeAt("S100", 0, 0, 0);
    int b = l.placeAt("S100", 500, 0, 0);
    int c = l.placeAt("S100", 900, 0, 0);
    l.connect({a, 1}, {b, 0});
    REQUIRE(l.pieces()[a].connections[1] == JointRef{b, 0});
    REQUIRE(l.pieces()[b].connections[0] == JointRef{a, 1});
    REQUIRE_THROWS_AS(l.connect({a, 1}, {c, 0}), LayoutError);
    REQUIRE_THROWS_AS(l.connect({c, 5}, {c, 0}), LayoutError);
}

TEST_CASE("four C90 close a circle") {
    Layout l(testCatalog());
    int first = l.placeAt("C90", 0, 0, 0);
    int last = first;
    for (int i = 0; i < 3; ++i) last = l.placeAttached("C90");
    JointPose end = l.jointPose({last, 1});
    JointPose start = l.jointPose({first, 0});
    requireNear(end.pos, start.pos);
    requireSameAngle(end.angle, start.angle + pi);  // heading continues into the first piece
    l.connect({last, 1}, {first, 0});
    REQUIRE(l.pieces()[first].connections[0] == JointRef{last, 1});
}

TEST_CASE("two S100 and four C90 close an oval") {
    Layout l(testCatalog());
    int first = l.placeAt("S100", 0, 0, 0);
    l.placeAttached("C90");
    l.placeAttached("C90");
    l.placeAttached("S100");
    l.placeAttached("C90");
    int last = l.placeAttached("C90");
    requireNear(l.jointPose({last, 1}).pos, l.jointPose({first, 0}).pos);
    requireSameAngle(l.jointPose({last, 1}).angle, l.jointPose({first, 0}).angle + pi);
}

TEST_CASE("the switch dump has one line per switch, by id or else index, naming the branch") {
    Layout l(testCatalog());
    l.placeAt("S100", 0, 0, 0);
    l.placeAt("TS", 0, 100, 0, 0, "west");
    l.placeAt("TS", 0, 200, 0, 1);
    REQUIRE(describeSwitches(l) == "switch_west=B\nswitch_2=C\n");
}

TEST_CASE("a placed piece's local points and paths map into the world by its pose") {
    PlacedPiece p;
    p.pos = {100, 200};
    p.angle = pi / 2;
    requireNear(toWorld(p, Vec2{10, 5}), {95, 210});
    const Path path = toWorld(p, makeLC().paths.at({0, 1}));  // a line, then an arc
    requireNear(path.pointAt(0), {100, 200});
    requireNear(path.pointAt(1), {0, 350});  // local (150, 100)
    requireSameAngle(path.headingAt(0), pi / 2);
    requireSameAngle(path.headingAt(1), pi);
}

TEST_CASE("the switch dump names a three-way switch's branch B, C or D") {
    Layout l(testCatalog());
    for (int state : {0, 1, 2}) l.placeAt("TW", 0, 100 * state, 0, state);
    REQUIRE(describeSwitches(l) == "switch_0=B\nswitch_1=C\nswitch_2=D\n");
}
