// Loading exact-system GameMaps (the real exact catalogue: it is the only exact catalogue).
#include <catch2/catch_test_macros.hpp>

#include <catch2/matchers/catch_matchers_string.hpp>

#include <numbers>
#include <string>

#include "tolerance.hpp"
#include "train/exact_catalog.hpp"
#include "train/gamemap.hpp"

using namespace train;
using namespace train::testing;

namespace {

const char* kAnchor = R"("anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 0})";

std::string exactMap(const std::string& pieces, const std::string& extra = "") {
    return R"({"format": 1, "trackSystem": "exact", "size": [3000, 3000], "pieces": [)" + pieces +
           "]" + extra + "}";
}

// A ring of `curves` (type names) round from the anchor: the first is the anchor, each next
// attaches by default, and the last B is declared to meet the anchor's A.
std::string ring(const std::vector<std::string>& curves) {
    std::string pieces;
    for (std::size_t i = 0; i < curves.size(); ++i) {
        if (i) pieces += ",";
        pieces += R"({"id": "p)" + std::to_string(i) + R"(", "type": ")" + curves[i] + "\"";
        if (i == 0) pieces += std::string(", ") + kAnchor;
        pieces += "}";
    }
    std::string last = "p" + std::to_string(curves.size() - 1);
    return exactMap(pieces, R"(, "connections": [[{"piece": ")" + last +
                                R"(", "joint": "B"}, {"piece": "p0", "joint": "A"}]])");
}

void requireLoadError(const std::string& json, const std::vector<std::string>& expected) {
    LoadResult r = loadGameMap(json);
    REQUIRE_FALSE(r.ok());
    for (const auto& e : expected) REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring(e));
}

}  // namespace

TEST_CASE("an exact loop of twelve R1-30 closes and loads with double poses") {
    LoadResult r = loadGameMap(ring(std::vector<std::string>(12, "R1-30")));
    REQUIRE(r.ok());
    const Layout& l = r.map->layout;
    REQUIRE(l.pieces().size() == 12);
    REQUIRE(l.pieces()[0].connections[0] == JointRef{11, 1});
    REQUIRE(l.pieces()[11].connections[1] == JointRef{0, 0});
    // the anchor is at the origin, and the ring is a circle of R1 about (0, 356.5)
    requireNear(l.jointPose({0, 0}).pos, {0, 0});
    requireNear(l.jointPose({6, 0}).pos, {0, 713});
    requireSameAngle(l.jointPose({3, 0}).angle, std::numbers::pi * 1.5);
}

TEST_CASE("the anchor's position is in eighths of a mm and its heading a step of 15 degrees") {
    LoadResult r = loadGameMap(exactMap(R"({"type": "G250", "anchor": {"at": [[800, 0, 0, 0], [0, 8, 0, 0]], "heading": 2}})"));
    REQUIRE(r.ok());
    requireNear(r.map->layout.pieces()[0].pos, {100, std::numbers::sqrt2});
    requireSameAngle(r.map->layout.pieces()[0].angle, std::numbers::pi / 6);
}

TEST_CASE("a map with no track system field is a Fleischmann map") {
    // Fleischmann's catalogue has no G250: the exact type is named as belonging to the other system.
    requireLoadError(R"({"format": 1, "size": [100, 100], "pieces": [{"type": "G250", "at": [0, 0, 0]}]})",
                     {"G250", "exact"});
    LoadResult r = loadGameMap(R"({"format": 1, "size": [1000, 1000], "pieces": [{"type": "6101", "at": [0, 0, 0]}]})");
    REQUIRE(r.ok());
}

TEST_CASE("an unknown track system fails") {
    requireLoadError(R"({"format": 1, "trackSystem": "marklin", "size": [1, 1], "pieces": []})", {"marklin"});
}

TEST_CASE("a declared connection that misses in position names the pieces and joints") {
    // 11 x R1-30 + R1-15 + R2-15 turn through 375 - 15 = 360 degrees but end a little off
    std::vector<std::string> t(11, "R1-30");
    t.push_back("R1-15");
    t.push_back("R2-15");
    requireLoadError(ring(t), {"p12", "joint B", "p0", "joint A"});
}

TEST_CASE("a declared connection whose heading is 15 degrees off fails") {
    std::vector<std::string> t(11, "R1-30");
    t.push_back("R1-15");
    requireLoadError(ring(t), {"p11", "joint B", "p0", "joint A"});
}

TEST_CASE("a ring of R1-30 x 11, R1-15 x 2 closes exactly") {
    std::vector<std::string> t(11, "R1-30");
    t.push_back("R1-15");
    t.push_back("R1-15");
    REQUIRE(loadGameMap(ring(t)).ok());
}

TEST_CASE("a second anchor fails") {
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "G250", )") + kAnchor + "}," +
                              R"({"id": "b", "type": "G250", )" + kAnchor + "}"),
                     {"anchor", "'b'"});
}

TEST_CASE("the first piece must be the anchor, and only it has an absolute pose") {
    requireLoadError(exactMap(R"({"type": "G250"})"), {"first piece must use 'anchor'"});
    requireLoadError(exactMap(R"({"type": "G250", "at": [0, 0, 0]})"), {"'at'", "anchor"});
    requireLoadError(exactMap(std::string(R"({"type": "G250", )") + kAnchor + "}," + R"({"type": "G250", "at": [0, 0, 0]})"),
                     {"'at'"});
}

TEST_CASE("anchor coordinates must be integers and the heading 0 to 23") {
    requireLoadError(exactMap(R"({"type": "G250", "anchor": {"at": [[0.5, 0, 0, 0], [0, 0, 0, 0]], "heading": 0}})"), {"anchor"});
    requireLoadError(exactMap(R"({"type": "G250", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 24}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "G250", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": -1}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "G250", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 1.5}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "G250", "anchor": {"at": [[0, 0, 0], [0, 0, 0, 0]], "heading": 0}})"), {"anchor"});
}

TEST_CASE("a piece type from the Fleischmann system fails in an exact map") {
    requireLoadError(exactMap(std::string(R"({"type": "6101", )") + kAnchor + "}"), {"6101", "fleischmann"});
    requireLoadError(exactMap(std::string(R"({"type": "G250", )") + kAnchor + "}," + R"({"type": "6101"})"),
                     {"6101", "fleischmann"});
}

TEST_CASE("an anchor in a Fleischmann map fails") {
    requireLoadError(R"({"format": 1, "size": [100, 100], "pieces": [{"type": "6101", "anchor": {"at": [[0,0,0,0],[0,0,0,0]], "heading": 0}}]})",
                     {"anchor", "exact"});
}

TEST_CASE("attaching to an explicit joint, and to a joint that is taken") {
    LoadResult r = loadGameMap(exactMap(std::string(R"({"id": "a", "type": "W15L", )") + kAnchor + "}," +
                                        R"({"id": "b", "type": "G250", "attach": {"joint": "A", "to": {"piece": "a", "joint": "C"}}})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[0].connections[2] == JointRef{1, 0});
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "W15L", )") + kAnchor + "}," +
                              R"({"id": "b", "type": "G250", "attach": {"joint": "A", "to": {"piece": "a", "joint": "C"}}},
                                  {"id": "c", "type": "G250", "attach": {"joint": "A", "to": {"piece": "a", "joint": "C"}}})"),
                     {"'a'", "joint C"});
}
