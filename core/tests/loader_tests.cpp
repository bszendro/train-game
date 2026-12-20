// Loading GameMaps: the file format, ids, attach defaults, states, drive boxes and the train
// start, on the test catalog's pieces (test_catalog.hpp). How pieces are placed and connections
// checked exactly is in exact_loader_tests.cpp.
#include <catch2/catch_test_macros.hpp>

#include <catch2/matchers/catch_matchers_string.hpp>

#include <numbers>

#include "test_catalog.hpp"
#include "tolerance.hpp"
#include "train/drive_box.hpp"
#include "train/gamemap.hpp"

using namespace train;
using namespace train::testing;
constexpr double pi = std::numbers::pi;

namespace {

LoadResult load(const std::string& json, double bogieSpacing = kBogieSpacing) {
    return loadGameMap(json, testExactCatalog(), testExactJoints(), bogieSpacing);
}

// Loading must fail, and the message must name the problem.
void requireLoadError(const std::string& json, const std::string& expected) {
    LoadResult r = load(json);
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring(expected));
}

std::string withPieces(const std::string& pieces, const std::string& extra = "") {
    return R"({"format": 1, "size": [1000, 500], "pieces": [)" + pieces + "]" +
           extra + "}";
}

// An anchor at (x, y) mm, turned `heading` steps of 15 degrees.
std::string anchor(int xMm, int yMm, int heading = 0) {
    return R"("anchor": {"at": [[)" + std::to_string(8 * xMm) + R"(, 0, 0, 0], [)" + std::to_string(8 * yMm) +
           R"(, 0, 0, 0]], "heading": )" + std::to_string(heading) + "}";
}

const std::string kOrigin = anchor(0, 0);

}  // namespace

TEST_CASE("a valid file loads with poses, connections and defaults") {
    const std::string json = R"({
      // comments are allowed
      "format": 1,
      "size": [1000, 500],
      "pieces": [
        { "id": "start", "type": "S100", )" + anchor(10, 20, 6) + R"( },
        { "type": "C90" },
        { "id": "branch", "type": "SW", "state": 1,
          "attach": { "joint": "A", "to": { "piece": "start", "joint": "A" } } }
      ],
      "train": { "start": { "piece": "start", "entry": "A", "distance": 50 }, "speed": 200 }
    })";
    LoadResult r = load(json);
    REQUIRE(r.ok());
    const GameMap& m = *r.map;
    requireNear(m.size, {1000, 500});
    REQUIRE(m.train.has_value());
    const auto& ps = m.layout.pieces();
    REQUIRE(ps.size() == 3);
    // piece 0: anchored at (10,20), 90 degrees; joint B at (10, 120)
    requireNear(m.layout.jointPose({0, 1}).pos, {10, 120});
    // piece 1: default attach, my A -> piece 0's first free joint past its A (B)
    REQUIRE(ps[1].connections[0] == JointRef{0, 1});
    requireNear(m.layout.jointPose({1, 0}).pos, {10, 120});
    REQUIRE(ps[1].state == 0);
    // piece 2: explicit target start.A, state 1
    REQUIRE(ps[2].state == 1);
    REQUIRE(ps[0].connections[0] == JointRef{2, 0});
    requireNear(m.layout.jointPose({2, 0}).pos, {10, 20});
    requireSameAngle(m.layout.jointPose({2, 0}).angle, pi / 2);  // opposite of the target's 3pi/2
    requireNear(m.layout.jointPose({2, 1}).pos, {10, -80});
    REQUIRE(ps[2].id == "branch");
}

TEST_CASE("a declared connection is made both ways") {
    LoadResult r = load(withPieces(R"({"id": "a", "type": "C90", )" + kOrigin + R"(}, {"type": "C90"},
                                     {"type": "C90"}, {"id": "d", "type": "C90"})",
                                   R"(, "connections": [[{"piece": "d", "joint": "B"},
                                                         {"piece": "a", "joint": "A"}]])"));
    REQUIRE(r.ok());
    const auto& ps = r.map->layout.pieces();
    REQUIRE(ps[3].connections[1] == JointRef{0, 0});
    REQUIRE(ps[0].connections[0] == JointRef{3, 1});
}

TEST_CASE("a missing file fails and the message names the file") {
    LoadResult r = loadGameMapFile("no/such/file.json", testExactCatalog(), testExactJoints());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("cannot read file"));
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("no/such/file.json"));
}

TEST_CASE("a directory is reported as unreadable, not as invalid JSON") {
    LoadResult r = loadGameMapFile(".", testExactCatalog(), testExactJoints());
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("cannot read file"));
}

TEST_CASE("an error message is a single line even when it quotes a name with a newline") {
    LoadResult r = load(withPieces(R"({"type": "a\nb", )" + kOrigin + "}"));
    REQUIRE_FALSE(r.ok());
    REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring("unknown piece type 'a b'"));
    REQUIRE(r.error.find('\n') == std::string::npos);
}

TEST_CASE("an unknown joint in attach fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", )" + kOrigin + R"(},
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
    requireLoadError(withPieces(R"({"type": "X9", )" + kOrigin + "}"), "unknown piece type 'X9'");
}

TEST_CASE("a duplicate id fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", )" + kOrigin + R"(},
                                  {"id": "a", "type": "S100"})"),
                     "duplicate id 'a'");
}

TEST_CASE("a reference to an unknown id fails") {
    requireLoadError(withPieces(R"({"type": "S100", )" + kOrigin + "}",
                                R"(, "connections": [[{"piece": "nope", "joint": "A"},
                                                      {"piece": "nope", "joint": "B"}]])"),
                     "unknown piece id 'nope'");
    requireLoadError(withPieces(R"({"type": "S100", )" + kOrigin + R"(},
                                  {"type": "S100", "attach": {"to": {"piece": "nope", "joint": "B"}}})"),
                     "unknown piece id 'nope'");
}

TEST_CASE("a reference to an unknown joint fails") {
    requireLoadError(withPieces(R"({"id": "a", "type": "S100", )" + kOrigin + R"(},
                                  {"id": "b", "type": "S100"})",
                                R"(, "connections": [[{"piece": "a", "joint": "Z"},
                                                      {"piece": "b", "joint": "B"}]])"),
                     "unknown joint 'Z' of 'S100'");
}

namespace {

std::string withTrain(const std::string& train) {
    return withPieces(R"({"id": "a", "type": "S100", )" + kOrigin + R"(},
                        {"id": "sw", "type": "SW", "state": 1, "attach": {}})",
                      R"(, "train": )" + train);
}

}  // namespace

TEST_CASE("a valid train start and speed load as a bogie position") {
    LoadResult r = load(withTrain(R"({"start": {"piece": "a", "entry": "A", "distance": 100}, "speed": -250})"), 40);
    REQUIRE(r.ok());
    REQUIRE(r.map->train.has_value());
    REQUIRE(r.map->train->start == BogiePos{0, 0, 1, 100});
    REQUIRE(r.map->train->speed == -250);
}

TEST_CASE("the train start follows the piece's state and entry") {
    LoadResult r = load(withTrain(R"({"start": {"piece": "sw", "entry": "A", "distance": 5}, "speed": 10})"), 4);
    REQUIRE(r.ok());
    REQUIRE(r.map->train->start == BogiePos{1, 0, 2, 5});  // state 1 routes A -> C
}

TEST_CASE("speed defaults to 0 and a missing train is allowed") {
    LoadResult r = load(withTrain(R"({"start": {"piece": "a", "entry": "B", "distance": 0}})"), 0);
    REQUIRE(r.ok());
    REQUIRE(r.map->train->speed == 0);
    REQUIRE(r.map->train->start == BogiePos{0, 1, 0, 0});
    LoadResult none = load(withPieces(R"({"type": "S100", )" + kOrigin + "}"));
    REQUIRE(none.ok());
    REQUIRE_FALSE(none.map->train.has_value());
}

TEST_CASE("train start errors name the problem") {
    auto start = [](const std::string& body) { return withTrain(R"({"start": )" + body + "}"); };
    requireLoadError(start(R"({"piece": "zz", "entry": "A", "distance": 0})"),
                     "unknown piece id 'zz'");
    requireLoadError(start(R"({"piece": "a", "entry": "Z", "distance": 0})"), "unknown joint 'Z'");
    requireLoadError(start(R"({"piece": "a", "entry": "C", "distance": 0})"), "unknown joint 'C'");
    requireLoadError(start(R"({"piece": "sw", "entry": "B", "distance": 0})"), "can't be entered");
    requireLoadError(start(R"({"piece": "a", "entry": "A", "distance": 100.5})"), "distance");
    requireLoadError(start(R"({"piece": "a", "entry": "A", "distance": -1})"), "distance");
    requireLoadError(start(R"({"piece": "a", "entry": "A"})"), "distance");
}

TEST_CASE("a rear bogie off the track fails the load") {
    requireLoadError(
        withPieces(R"({"id": "a", "type": "S100", )" + kOrigin + "}",
                   R"(, "train": {"start": {"piece": "a", "entry": "A", "distance": 50}})"),
        "rear bogie");
}

TEST_CASE("a malformed train object fails") {
    requireLoadError(withTrain(R"({"speed": 1})"), "train.start");
    requireLoadError(withTrain(R"({"start": {"piece": "a", "entry": "A", "distance": 0}, "speed": "fast"})"),
                     "speed");
}

TEST_CASE("a state outside the piece type's states fails, naming the piece") {
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": 2, )" + kOrigin + "}"),
                     "unknown state 2 of piece 'x' (SW)");
    requireLoadError(withPieces(R"({"id": "x", "type": "S100", "state": 1, )" + kOrigin + "}"),
                     "unknown state 1 of piece 'x' (S100)");
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": -1, )" + kOrigin + "}"),
                     "unknown state -1 of piece 'x' (SW)");
    // A piece without an id is named by its index; an attached piece is checked too.
    requireLoadError(withPieces(R"({"type": "S100", )" + kOrigin + R"(}, {"type": "SW", "state": 2})"),
                     "unknown state 2 of piece 1 (SW)");
}

TEST_CASE("a state that isn't an integer fails, naming the piece") {
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": 1.5, )" + kOrigin + "}"),
                     "state 1.5 of piece 'x' (SW) is not an integer");
    requireLoadError(withPieces(R"({"type": "S100", )" + kOrigin + R"(}, {"type": "SW", "state": true})"),
                     "state true of piece 1 (SW) is not an integer");
}

TEST_CASE("a buffer stop loads and connects, and the train can't start on it") {
    const std::string pieces = R"({"id": "a", "type": "S100", )" + kOrigin + R"(},
                                  {"id": "stop", "type": "BS"})";
    LoadResult r = load(withPieces(pieces));
    REQUIRE(r.ok());
    REQUIRE(r.map->layout.pieces()[0].connections[1] == JointRef{1, 0});
    requireNear(r.map->layout.jointPose({1, 0}).pos, {100, 0});
    requireLoadError(
        withPieces(pieces,
                   R"(, "train": {"start": {"piece": "stop", "entry": "A", "distance": 0}})"),
        "can't be entered");
}

// TS's box is at (50, -30) with the track to its left; TSm's at (50, 30), the track to its right.
TEST_CASE("flipDriveBox mirrors the drive box to the other side of the track") {
    auto single = [](const std::string& piece) {
        LoadResult r = load(withPieces(piece));
        REQUIRE(r.ok());
        return std::move(*r.map);
    };
    const GameMap turned = single(R"({"type": "TS", )" + anchor(100, 200, 6) + R"(, "flipDriveBox": true})");
    const Layout& l = turned.layout;
    // local (50, 30), turned 90 degrees
    requireNear(driveBoxPose(l, DriveBoxRef{0})->centre, {70, 250});
    requireNear(driveBoxPose(l, DriveBoxRef{0})->towardTrack, {1, 0});
    requireSameAngle(driveBoxPose(l, DriveBoxRef{0})->angle, pi / 2);
    requireNear(*driveKnob(l, DriveBoxRef{0}), {70 + kDriveKnobOffset, 250});  // still toward the track
    REQUIRE(driveBoxAt(l, {70, 250}, 0) == DriveBoxRef{0});
    REQUIRE_FALSE(driveBoxAt(l, {130, 250}, 0));
    const GameMap mirrored = single(R"({"type": "TSm", )" + anchor(500, 200) + R"(, "flipDriveBox": true})");
    requireNear(driveBoxPose(mirrored.layout, DriveBoxRef{0})->centre, {550, 170});
    requireNear(driveBoxPose(mirrored.layout, DriveBoxRef{0})->towardTrack, {0, 1});
    const GameMap unflipped = single(R"({"type": "TS", )" + anchor(700, 200) + R"(, "flipDriveBox": false})");
    requireNear(driveBoxPose(unflipped.layout, DriveBoxRef{0})->centre, {750, 170});  // false: not mirrored
}

TEST_CASE("flipDriveBox on an attached piece mirrors its box too") {
    LoadResult r = load(withPieces(R"({"type": "S100", )" + kOrigin + R"(},
                                     {"type": "TS", "flipDriveBox": true})"));
    REQUIRE(r.ok());
    requireNear(driveBoxPose(r.map->layout, DriveBoxRef{1})->centre, {150, 30});  // TS at (100, 0)
}

TEST_CASE("a flipDriveBox that isn't a boolean fails, naming the piece") {
    requireLoadError(
        withPieces(R"({"id": "x", "type": "TS", )" + kOrigin + R"(, "flipDriveBox": "yes"})"),
        R"(flipDriveBox "yes" of piece 'x' (TS) is not true or false)");
    requireLoadError(withPieces(R"({"type": "S100", )" + kOrigin + R"(},
                                   {"type": "TS", "flipDriveBox": 1})"),
                     "flipDriveBox 1 of piece 1 (TS) is not true or false");
}

// TW's boxes are at (50, 30) and (50, -30), each 30 from the straight.
TEST_CASE("flipDriveBox mirrors both boxes of a switch with two") {
    LoadResult r = load(withPieces(R"({"type": "TW", )" + anchor(100, 200) + R"(, "flipDriveBox": true})"));
    REQUIRE(r.ok());
    const Layout& l = r.map->layout;
    requireNear(driveBoxPose(l, DriveBoxRef{0, 0})->centre, {150, 170});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 0})->towardTrack, {0, 1});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 1})->centre, {150, 230});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 1})->towardTrack, {0, -1});
    REQUIRE(driveBoxAt(l, {150, 170}, 0) == DriveBoxRef{0, 0});  // the left box, now below
}
