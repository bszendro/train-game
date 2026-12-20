// Loading exact-system GameMaps, on the small exact test pieces (test_catalog.hpp). The only
// names from the real catalogues here are in the test of which system a piece type belongs to.
#include <catch2/catch_test_macros.hpp>

#include <catch2/matchers/catch_matchers_string.hpp>

#include <numbers>
#include <string>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/gamemap.hpp"

using namespace train;
using namespace train::testing;

namespace {

const char* kAnchor = R"("anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 0})";

std::string exactMap(const std::string& pieces, const std::string& extra = "") {
    return R"({"format": 1, "trackSystem": "exact", "size": [3000, 3000], "pieces": [)" + pieces +
           "]" + extra + "}";
}

LoadResult load(const std::string& json) { return loadGameMap(json, testExactCatalog(), testExactJoints()); }

std::string attachTo(const std::string& piece, const std::string& joint = "B", const std::string& mine = "A") {
    return R"("attach": {"joint": ")" + mine + R"(", "to": {"piece": ")" + piece + R"(", "joint": ")" + joint + R"("}})";
}

// A ring of `curves` (type names) round from the anchor: the first is the anchor, each next
// attaches to the B of the one before, and the last B is declared to meet the anchor's A.
std::string ring(const std::vector<std::string>& curves) {
    std::string pieces;
    for (std::size_t i = 0; i < curves.size(); ++i) {
        if (i) pieces += ",";
        pieces += R"({"id": "p)" + std::to_string(i) + R"(", "type": ")" + curves[i] + "\"";
        pieces += i == 0 ? std::string(", ") + kAnchor : ", " + attachTo("p" + std::to_string(i - 1));
        pieces += "}";
    }
    std::string last = "p" + std::to_string(curves.size() - 1);
    return exactMap(pieces, R"(, "connections": [[{"piece": ")" + last +
                                R"(", "joint": "B"}, {"piece": "p0", "joint": "A"}]])");
}

void requireLoadError(const LoadResult& r, const std::vector<std::string>& expected) {
    REQUIRE_FALSE(r.ok());
    for (const auto& e : expected) REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring(e));
}

void requireLoadError(const std::string& json, const std::vector<std::string>& expected) {
    requireLoadError(load(json), expected);
}

std::vector<std::string> sized(int n, const std::string& type) { return std::vector<std::string>(n, type); }

}  // namespace

TEST_CASE("an exact loop of twelve curves closes and loads with double poses") {
    LoadResult r = load(ring(sized(12, "XC")));
    REQUIRE(r.ok());
    const Layout& l = r.map->layout;
    REQUIRE(l.pieces().size() == 12);
    REQUIRE(l.pieces()[0].connections[0] == JointRef{11, 1});
    REQUIRE(l.pieces()[11].connections[1] == JointRef{0, 0});
    // the anchor is at the origin, and the ring is a circle of radius 400 about (0, 400)
    requireNear(l.jointPose({0, 0}).pos, {0, 0});
    requireNear(l.jointPose({6, 0}).pos, {0, 800});
    requireSameAngle(l.jointPose({3, 0}).angle, std::numbers::pi * 1.5);
}

TEST_CASE("the anchor's position is in eighths of a mm and its heading a step of 15 degrees") {
    LoadResult r = load(exactMap(R"({"type": "XS", "anchor": {"at": [[800, 0, 0, 0], [0, 8, 0, 0]], "heading": 2}})"));
    REQUIRE(r.ok());
    requireNear(r.map->layout.pieces()[0].pos, {100, std::numbers::sqrt2});
    requireSameAngle(r.map->layout.pieces()[0].angle, std::numbers::pi / 6);
}

TEST_CASE("an unknown track system fails") {
    requireLoadError(R"({"format": 1, "trackSystem": "marklin", "size": [1, 1], "pieces": []})", {"marklin"});
}

TEST_CASE("a declared connection that misses in position names the pieces and joints") {
    // eleven XC, an XD and an XE turn through 345 + 15 + 15 - 15... : headings close, positions don't
    std::vector<std::string> t = sized(11, "XC");
    t.push_back("XD");
    t.push_back("XE");
    requireLoadError(ring(t), {"p12", "joint B", "p0", "joint A", "positions differ"});
}

TEST_CASE("a declared connection whose heading is 15 degrees off fails") {
    std::vector<std::string> t = sized(11, "XC");
    t.push_back("XD");
    requireLoadError(ring(t), {"p11", "joint B", "p0", "joint A", "opposite"});
}

TEST_CASE("a ring of eleven XC and two XD closes exactly") {
    std::vector<std::string> t = sized(11, "XC");
    t.push_back("XD");
    t.push_back("XD");
    REQUIRE(load(ring(t)).ok());
}

TEST_CASE("a second anchor fails, naming the piece and joint") {
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "XS", )") + kAnchor + "}," +
                              R"({"id": "b", "type": "XS", )" + kAnchor + "}"),
                     {"anchor", "piece 'b'", "joint A"});
}

TEST_CASE("the first piece must be the anchor, and only it has an absolute pose") {
    requireLoadError(exactMap(R"({"type": "XS"})"), {"first piece must use 'anchor'"});
    requireLoadError(exactMap(R"({"type": "XS", "at": [0, 0, 0]})"), {"'at'", "anchor", "piece 0", "joint A"});
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "XS", )") + kAnchor + "}," +
                              R"({"id": "b", "type": "XS", "at": [0, 0, 0], "attach": {"joint": "B"}})"),
                     {"'at'", "piece 'b'", "joint B"});
}

TEST_CASE("a piece with no attach goes with its A on the anchor's B") {
    LoadResult r = load(exactMap(std::string(R"({"id": "a", "type": "XS", )") + kAnchor + "}," + R"({"type": "XS"})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[1].connections[0] == JointRef{0, 1});
    requireNear(r.map->layout.pieces()[1].pos, {250, 0});
}

namespace {
// An anchor 'a' of `type`, then `rest`.
std::string fromAnchor(const std::string& type, const std::string& rest, const std::string& extra = "") {
    return exactMap(R"({"id": "a", "type": ")" + type + "\", " + kAnchor + "}," + rest, extra);
}
}  // namespace

TEST_CASE("an attach with only a joint goes on the previous piece's first free joint") {
    LoadResult r = load(fromAnchor("XS", R"({"type": "XS", "attach": {"joint": "B"}})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[1].connections[1] == JointRef{0, 1});
    requireNear(r.map->layout.pieces()[1].pos, {500, 0});
}

TEST_CASE("an attach with only a target attaches joint A, and reaches the anchor's A") {
    LoadResult r = load(fromAnchor("XS", R"({"type": "XS", "attach": {"to": {"piece": "a", "joint": "A"}}})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[1].connections[0] == JointRef{0, 0});
    requireNear(r.map->layout.pieces()[1].pos, {0, 0});
}

TEST_CASE("the previous piece is the one before in the file, even when it attached by an explicit target") {
    LoadResult r = load(fromAnchor("XT", R"({"type": "XS", )" + attachTo("a", "C") + "}," + R"({"type": "XS"})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[2].connections[0] == JointRef{1, 1});
    requireNear(r.map->layout.pieces()[2].pos, {500, 100});
}

TEST_CASE("only the anchor's A is skipped: on any other piece the first free joint may be A") {
    LoadResult r = load(fromAnchor("XS", R"({"type": "XS", "attach": {"joint": "B"}},{"type": "XS"})"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[2].connections[0] == JointRef{1, 0});
    requireNear(r.map->layout.pieces()[2].pos, {500, 0});
}

TEST_CASE("a joint taken only by a declared connection is still free when the default is resolved") {
    // b's B is in the declared connections, yet c defaults onto it, so the declaration finds it taken
    requireLoadError(fromAnchor("XS", R"({"id": "b", "type": "XS"},{"id": "c", "type": "XS"})",
                                R"(, "connections": [[{"piece": "b", "joint": "B"}, {"piece": "c", "joint": "A"}]])"),
                     {"piece 'b'", "joint B", "already connected"});
}

TEST_CASE("a previous piece with no free joint fails, naming both pieces") {
    requireLoadError(fromAnchor("XS", R"({"id": "end", "type": "XB"},{"id": "next", "type": "XS"})"),
                     {"piece 'next' (XS)", "previous piece 'end' (XB)", "no free joint"});
}

TEST_CASE("a ring written with the defaults closes, and its declared closing connection is checked") {
    std::string rest;
    for (int i = 1; i < 11; ++i) rest += std::string(i > 1 ? "," : "") + R"({"type": "XC"})";
    const std::string closing = R"(, "connections": [[{"piece": "last", "joint": "B"}, {"piece": "a", "joint": "A"}]])";
    REQUIRE(load(fromAnchor("XC", rest + R"(,{"id": "last", "type": "XC"})", closing)).ok());
    requireLoadError(fromAnchor("XC", rest + R"(,{"id": "last", "type": "XD"})", closing),
                     {"'last'", "joint B", "joint A", "do not meet exactly"});
}

TEST_CASE("anchor coordinates must be integers and the heading 0 to 23") {
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0.5, 0, 0, 0], [0, 0, 0, 0]], "heading": 0}})"), {"anchor"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 24}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": -1}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 1.5}})"), {"heading"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0], [0, 0, 0, 0]], "heading": 0}})"), {"anchor"});
}

TEST_CASE("a heading outside the int range is a load error, not a wrapped value") {
    // 4294967296 + 5 would read as 5 through a plain int conversion
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 4294967301}})"), {"heading", "0 to 23"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": -4294967291}})"), {"heading", "0 to 23"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[0, 0, 0, 0], [0, 0, 0, 0]], "heading": 18446744073709551615}})"), {"heading", "0 to 23"});
    requireLoadError(exactMap(R"({"type": "XS", "anchor": {"at": [[18446744073709551615, 0, 0, 0], [0, 0, 0, 0]], "heading": 0}})"), {"anchor", "coefficients"});
}

TEST_CASE("coefficients that overflow while placing name the pieces and joints") {
    // the anchor's x is the largest int64: the next piece's joint is further along and overflows
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "XS", "anchor": {"at": [[9223372036854775807, 0, 0, 0], [0, 0, 0, 0]], "heading": 0}},)") +
                              R"({"id": "b", "type": "XS", )" + attachTo("a") + "}"),
                     {"overflow", "piece 'a'", "joint B"});
}

TEST_CASE("a piece type from the other system fails, naming the piece") {
    // the real catalogues: which system a type belongs to is a fact about them
    requireLoadError(loadGameMap(exactMap(std::string(R"({"type": "6101", )") + kAnchor + "}")),
                     {"piece 0", "6101", "fleischmann"});
    requireLoadError(loadGameMap(exactMap(std::string(R"({"id": "a", "type": "G250", )") + kAnchor + "}," +
                                          R"({"id": "b", "type": "6101", "attach": {"to": {"piece": "a", "joint": "B"}}})")),
                     {"piece 'b'", "6101", "fleischmann"});
    // and the other way round
    requireLoadError(loadGameMap(R"({"format": 1, "size": [100, 100], "pieces": [{"type": "G250", "at": [0, 0, 0]}]})"),
                     {"piece 0", "G250", "exact"});
    REQUIRE(loadGameMap(R"({"format": 1, "size": [1000, 1000], "pieces": [{"type": "6101", "at": [0, 0, 0]}]})").ok());
}

TEST_CASE("an anchor in a Fleischmann map fails") {
    requireLoadError(loadGameMap(R"({"format": 1, "size": [100, 100], "pieces": [{"type": "6101", "anchor": {"at": [[0,0,0,0],[0,0,0,0]], "heading": 0}}]})",
                                 testCatalog()),
                     {"unknown piece type"});  // the test catalogue has no 6101
    requireLoadError(loadGameMap(R"({"format": 1, "size": [100, 100], "pieces": [{"type": "S100", "anchor": {"at": [[0,0,0,0],[0,0,0,0]], "heading": 0}}]})",
                                 testCatalog()),
                     {"anchor", "exact"});
}

TEST_CASE("attaching to an explicit joint, and to a joint that is taken") {
    LoadResult r = load(exactMap(std::string(R"({"id": "a", "type": "XT", )") + kAnchor + "}," +
                                 R"({"id": "b", "type": "XS", )" + attachTo("a", "C") + "}"));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[0].connections[2] == JointRef{1, 0});
    requireLoadError(exactMap(std::string(R"({"id": "a", "type": "XT", )") + kAnchor + "}," +
                              R"({"id": "b", "type": "XS", )" + attachTo("a", "C") + "}," +
                              R"({"id": "c", "type": "XS", )" + attachTo("a", "C") + "}"),
                     {"'a'", "joint C"});
}
