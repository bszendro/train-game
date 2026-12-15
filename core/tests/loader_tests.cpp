#include <catch2/catch_test_macros.hpp>

#include <catch2/matchers/catch_matchers_string.hpp>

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

namespace {

// Loading must fail, and the message must name the problem.
void requireLoadError(const std::string& json, const std::string& expected) {
    LoadResult r = loadGameMap(json, testCatalog());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring(expected));
}

std::string withPieces(const std::string& pieces, const std::string& extra = "") {
    return R"({"format": 1, "size": [1000, 500], "pieces": [)" + pieces + "]" + extra + "}";
}

}  // namespace

TEST_CASE("a missing file fails and the message names the file") {
    LoadResult r = loadGameMapFile("no/such/file.json", testCatalog());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("cannot read file"));
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("no/such/file.json"));
}

TEST_CASE("a directory is reported as unreadable, not as invalid JSON") {
    LoadResult r = loadGameMapFile(".", testCatalog());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("cannot read file"));
}

TEST_CASE("an error message is a single line even when it quotes a name with a newline") {
    LoadResult r = loadGameMap(withPieces(R"({"type": "a\nb", "at": [0, 0, 0]})"), testCatalog());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("unknown piece type 'a b'"));
    REQUIRE(r.error.find('\n') == std::string::npos);
}

TEST_CASE("an unknown joint in attach fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                                  {"type": "S100", "attach": {"joint": "Z"}})"),
                     "unknown joint 'Z' of 'S100'");
}

TEST_CASE("bad JSON fails") { requireLoadError("{ \"format\": 1,, }", "invalid JSON"); }

TEST_CASE("an unknown format fails") {
    requireLoadError(R"({"format": 2, "size": [1, 1], "pieces": []})", "unknown format 2");
}

TEST_CASE("a missing format fails") {
    requireLoadError(R"({"size": [1, 1], "pieces": []})", "format");
}

TEST_CASE("a missing size fails") {
    requireLoadError(R"({"format": 1, "pieces": []})", "size");
}

TEST_CASE("a malformed size fails") {
    requireLoadError(R"({"format": 1, "size": [100], "pieces": []})", "size");
    requireLoadError(R"({"format": 1, "size": "big", "pieces": []})", "size");
    requireLoadError(R"({"format": 1, "size": [0, 500], "pieces": []})", "size");
}

TEST_CASE("an unknown piece type fails") {
    requireLoadError(withPieces(R"({"type": "X9", "at": [0, 0, 0]})"), "unknown piece type 'X9'");
}

TEST_CASE("a first piece without at fails") {
    requireLoadError(withPieces(R"({"type": "S100"})"), "first piece must use 'at'");
}

TEST_CASE("a piece with both at and attach fails") {
    requireLoadError(withPieces(R"({"type": "S100", "at": [0, 0, 0]},
                                  {"type": "S100", "at": [0, 0, 0], "attach": {}})"),
                     "both 'at' and 'attach'");
}

TEST_CASE("a duplicate id fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                                  {"id": "a", "type": "S100"})"),
                     "duplicate id 'a'");
}

TEST_CASE("a reference to an unknown id fails") {
    requireLoadError(withPieces(R"({"type": "S100", "at": [0, 0, 0]})",
                                R"(, "connections": [[{"piece": "nope", "joint": "A"},
                                                      {"piece": "nope", "joint": "B"}]])"),
                     "unknown piece id 'nope'");
}

TEST_CASE("a reference to an unknown joint fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                                  {"id": "b", "type": "S100", "at": [500, 0, 0]})",
                                R"(, "connections": [[{"piece": "a", "joint": "Z"},
                                                      {"piece": "b", "joint": "A"}]])"),
                     "unknown joint 'Z' of 'S100'");
}

TEST_CASE("a default target that cannot be resolved fails") {
    // A one-joint buffer stop, local to this test: nothing is left to attach to after it.
    Catalog catalog = testCatalog();
    PieceType stop;
    stop.id = "STOP";
    stop.joints = {{{0, 0}, std::numbers::pi}};
    stop.states = {State{{kDeadEnd}}};
    catalog[stop.id] = stop;
    LoadResult r = loadGameMap(withPieces(R"({"type": "S100", "at": [0, 0, 0]}, {"type": "STOP"},
                                           {"type": "S100"})"),
                               catalog);
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("no free joint"));
}

TEST_CASE("a joint connected twice fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                                  {"id": "b", "type": "S100"},
                                  {"id": "c", "type": "S100", "at": [900, 0, 0]})",
                                R"(, "connections": [[{"piece": "a", "joint": "B"},
                                                      {"piece": "c", "joint": "A"}]])"),
                     "connected twice");
}
