#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"

using namespace train;
using namespace train::testing;
using Catch::Matchers::WithinAbs;

TEST_CASE("a line path has its length and points proportional to distance") {
    Path p = makeS100().paths.at({0, 1});
    REQUIRE_THAT(p.length(), WithinAbs(100, kTolerance));
    requireNear(p.pointAt(0.25), {25, 0});
}

TEST_CASE("an arc path has length r*|sweep| and points on the circle") {
    Path p = makeC90().paths.at({0, 1});
    REQUIRE_THAT(p.length(), WithinAbs(100 * std::numbers::pi / 2, kTolerance));
    requireNear(p.pointAt(0), {0, 0});
    requireNear(p.pointAt(1), {100, 100});
    requireNear(p.pointAt(0.5), {100 * std::sin(std::numbers::pi / 4), 100 * (1 - std::cos(std::numbers::pi / 4))});
}

TEST_CASE("a path's length is the sum of its segments' lengths") {
    Path p = makeLC().paths.at({0, 1});
    REQUIRE_THAT(p.length(), WithinAbs(50 + 100 * std::numbers::pi / 2, kTolerance));
}

TEST_CASE("pointAt is proportional to distance over the whole segment sequence") {
    // 50 mm of line, then a quarter circle of r = 100 about (50, 100).
    Path p = makeLC().paths.at({0, 1});
    const double total = 50 + 100 * std::numbers::pi / 2;
    requireNear(p.pointAt(0), {0, 0});
    requireNear(p.pointAt(25 / total), {25, 0});
    requireNear(p.pointAt(50 / total), {50, 0});  // the boundary
    const double h = 100 * std::sin(std::numbers::pi / 4);
    requireNear(p.pointAt((50 + 100 * std::numbers::pi / 4) / total), {50 + h, 100 - h});
    requireNear(p.pointAt(1), {150, 100});
}

TEST_CASE("the heading is continuous across a tangent line to arc boundary") {
    Path p = makeLC().paths.at({0, 1});
    const double total = 50 + 100 * std::numbers::pi / 2;
    requireSameAngle(p.headingAt(0), 0);
    requireSameAngle(p.headingAt((50 - 1e-9) / total), 0);
    REQUIRE_THAT(p.headingAt((50 + 1e-9) / total), WithinAbs(0, kTolerance));
    requireSameAngle(p.headingAt((50 + 100 * std::numbers::pi / 4) / total), std::numbers::pi / 4);
    requireSameAngle(p.headingAt(1), std::numbers::pi / 2);
}

TEST_CASE("reversed() reverses the order of the segments and each segment") {
    Path p = makeLC().paths.at({0, 1});
    Path r = p.reversed();
    REQUIRE(r.segments.size() == 2);
    // The arc comes first, from (150, 100) back to (50, 0), then the line back to the origin.
    REQUIRE(r.segments[0].kind == Segment::Kind::Arc);
    requireNear(r.segments[0].pointAt(0), {150, 100});
    requireNear(r.segments[0].pointAt(1), {50, 0});
    REQUIRE(r.segments[1].kind == Segment::Kind::Line);
    requireNear(r.segments[1].pointAt(0), {50, 0});
    requireNear(r.segments[1].pointAt(1), {0, 0});
    for (double t : {0.0, 0.1, 50 / p.length(), 0.5, 0.9, 1.0}) {
        requireNear(r.pointAt(t), p.pointAt(1 - t));
        requireSameAngle(r.headingAt(t), p.headingAt(1 - t) + std::numbers::pi);
    }
}

TEST_CASE("every path's reverse is also a path, with the same points travelled backwards") {
    for (const PieceType& t : {makeS100(), makeC90(), makeLC(), makeSW()}) {
        for (const auto& [key, path] : t.paths) {
            auto rev = t.paths.find({key.second, key.first});
            REQUIRE(rev != t.paths.end());
            REQUIRE_THAT(rev->second.length(), WithinAbs(path.length(), kTolerance));
            requireNear(rev->second.pointAt(0.3), path.pointAt(0.7));
        }
    }
}

TEST_CASE("a state's route says where an entry joint leads, or that it can't be entered") {
    PieceType sw = makeSW();
    REQUIRE(sw.states.size() == 2);
    REQUIRE(sw.states[0].route[0] == 1);
    REQUIRE(sw.states[1].route[0] == 2);
    REQUIRE(sw.states[1].route[1] == kDeadEnd);
}

TEST_CASE("the branch a state leads to is where it routes the root") {
    REQUIRE(branchOf(makeTS(), 0) == 1);
    REQUIRE(branchOf(makeTS(), 1) == 2);
}
