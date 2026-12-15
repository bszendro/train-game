#include <catch2/catch_test_macros.hpp>

#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/gamemap.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;

TEST_CASE("a valid file loads with poses, connections and defaults") {
    const char* json = R"({
      // comments are allowed
      "format": 1,
      "size": [1000, 500],
      "pieces": [
        { "id": "start", "type": "S100", "at": [10, 20, 90] },
        { "type": "C90" },
        { "id": "branch", "type": "SW", "state": 1,
          "attach": { "joint": "A", "to": { "piece": "start", "joint": "A" } } },
        { "id": "far", "type": "S100", "at": [500, 0, 0] }
      ],
      "connections": [
        [ { "piece": "far", "joint": "A" }, { "piece": "branch", "joint": "B" } ]
      ],
      "train": { "start": { "piece": "start", "entry": "A", "distance": 50 }, "speed": 200 }
    })";
    LoadResult r = loadGameMap(json, testCatalog());
    REQUIRE(r.ok());
    const GameMap& m = *r.map;
    requireNear(m.size, {1000, 500});
    const auto& ps = m.layout.pieces();
    REQUIRE(ps.size() == 4);
    // piece 0: at (10,20), 90 degrees; joint B at (10, 120)
    requireNear(m.layout.jointPose({0, 1}).pos, {10, 120});
    // piece 1: default attach, my A -> piece 0's first free joint (B)
    REQUIRE(ps[1].connections[0] == JointRef{0, 1});
    requireNear(m.layout.jointPose({1, 0}).pos, {10, 120});
    REQUIRE(ps[1].state == 0);
    // piece 2: explicit target start.A, state 1
    REQUIRE(ps[2].state == 1);
    REQUIRE(ps[0].connections[0] == JointRef{2, 0});
    requireSameAngle(m.layout.jointPose({2, 0}).angle, pi / 2);  // opposite of the target's 3pi/2
    // connections array, both ways
    REQUIRE(ps[3].connections[0] == JointRef{2, 1});
    REQUIRE(ps[2].connections[1] == JointRef{3, 0});
    REQUIRE(ps[2].id == "branch");
}
