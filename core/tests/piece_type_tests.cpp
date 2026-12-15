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

TEST_CASE("every path's reverse is also a path, with the same points travelled backwards") {
    for (const PieceType& t : {makeS100(), makeC90(), makeSW()}) {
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
