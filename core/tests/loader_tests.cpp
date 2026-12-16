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

namespace {

std::string withTrain(const std::string& train) {
    return withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                        {"id": "sw", "type": "SW", "state": 1, "attach": {}})",
                      R"(, "train": )" + train);
}

}  // namespace

TEST_CASE("a valid train start and speed load as a bogie position") {
    LoadResult r = loadGameMap(
        withTrain(R"({"start": {"piece": "a", "entry": "A", "distance": 100}, "speed": -250})"),
        testCatalog(), 40);
    REQUIRE(r.ok());
    REQUIRE(r.map->train.has_value());
    REQUIRE(r.map->train->start == BogiePos{0, 0, 1, 100});
    REQUIRE(r.map->train->speed == -250);
}

TEST_CASE("the train start follows the piece's state and entry") {
    LoadResult r = loadGameMap(
        withTrain(R"({"start": {"piece": "sw", "entry": "A", "distance": 5}, "speed": 10})"),
        testCatalog(), 4);
    REQUIRE(r.ok());
    REQUIRE(r.map->train->start == BogiePos{1, 0, 2, 5});  // state 1 routes A -> C
}

TEST_CASE("speed defaults to 0 and a missing train is allowed") {
    LoadResult r = loadGameMap(
        withTrain(R"({"start": {"piece": "a", "entry": "B", "distance": 0}})"), testCatalog(), 0);
    REQUIRE(r.ok());
    REQUIRE(r.map->train->speed == 0);
    REQUIRE(r.map->train->start == BogiePos{0, 1, 0, 0});
    LoadResult none = loadGameMap(withPieces(R"({"type": "S100", "at": [0, 0, 0]})"), testCatalog());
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
        withPieces(R"({"id": "a", "type": "S100", "at": [0, 0, 0]})",
                   R"(, "train": {"start": {"piece": "a", "entry": "A", "distance": 50}})"),
        "rear bogie");
}

TEST_CASE("a malformed train object fails") {
    requireLoadError(withTrain(R"({"speed": 1})"), "train.start");
    requireLoadError(withTrain(R"({"start": {"piece": "a", "entry": "A", "distance": 0}, "speed": "fast"})"),
                     "speed");
}

TEST_CASE("a state outside the piece type's states fails, naming the piece") {
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": 2, "at": [0, 0, 0]})"),
                     "unknown state 2 of piece 'x' (SW)");
    requireLoadError(withPieces(R"({"id": "x", "type": "S100", "state": 1, "at": [0, 0, 0]})"),
                     "unknown state 1 of piece 'x' (S100)");
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": -1, "at": [0, 0, 0]})"),
                     "unknown state -1 of piece 'x' (SW)");
    // A piece without an id is named by its index; an attached piece is checked too.
    requireLoadError(withPieces(R"({"type": "S100", "at": [0, 0, 0]}, {"type": "SW", "state": 2})"),
                     "unknown state 2 of piece 1 (SW)");
}

TEST_CASE("a state that isn't an integer fails, naming the piece") {
    requireLoadError(withPieces(R"({"id": "x", "type": "SW", "state": 1.5, "at": [0, 0, 0]})"),
                     "state 1.5 of piece 'x' (SW) is not an integer");
    requireLoadError(withPieces(R"({"type": "S100", "at": [0, 0, 0]}, {"type": "SW", "state": true})"),
                     "state true of piece 1 (SW) is not an integer");
}

TEST_CASE("a buffer stop loads and connects, and the train can't start on it") {
    const std::string pieces = R"({"id": "a", "type": "S100", "at": [0, 0, 0]},
                                  {"id": "stop", "type": "BS"})";
    LoadResult r = loadGameMap(withPieces(pieces), testCatalog());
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
    LoadResult r = loadGameMap(
        withPieces(R"({"type": "TS", "at": [100, 200, 90], "flipDriveBox": true},
                      {"type": "TSm", "at": [500, 200, 0], "flipDriveBox": true},
                      {"type": "TS", "at": [700, 200, 0], "flipDriveBox": false})"),
        testCatalog());
    REQUIRE(r.ok());
    const Layout& l = r.map->layout;
    // local (50, 30), turned 90 degrees
    requireNear(driveBoxPose(l, DriveBoxRef{0})->centre, {70, 250});
    requireNear(driveBoxPose(l, DriveBoxRef{0})->towardTrack, {1, 0});
    requireSameAngle(driveBoxPose(l, DriveBoxRef{0})->angle, pi / 2);
    requireNear(*driveKnob(l, DriveBoxRef{0}), {70 + kDriveKnobOffset, 250});  // still toward the track
    requireNear(driveBoxPose(l, DriveBoxRef{1})->centre, {550, 170});
    requireNear(driveBoxPose(l, DriveBoxRef{1})->towardTrack, {0, 1});
    requireNear(driveBoxPose(l, DriveBoxRef{2})->centre, {750, 170});  // false: not mirrored
    REQUIRE(driveBoxAt(l, {70, 250}, 0) == DriveBoxRef{0});
    REQUIRE_FALSE(driveBoxAt(l, {130, 250}, 0));
}

TEST_CASE("a flipDriveBox that isn't a boolean fails, naming the piece") {
    requireLoadError(
        withPieces(R"({"id": "x", "type": "TS", "at": [0, 0, 0], "flipDriveBox": "yes"})"),
        R"(flipDriveBox "yes" of piece 'x' (TS) is not true or false)");
    requireLoadError(withPieces(R"({"type": "S100", "at": [0, 0, 0]},
                                   {"type": "TS", "flipDriveBox": 1})"),
                     "flipDriveBox 1 of piece 1 (TS) is not true or false");
}

// TW's boxes are at (50, 30) and (50, -30), each 30 from the straight.
TEST_CASE("flipDriveBox mirrors both boxes of a switch with two") {
    LoadResult r = loadGameMap(
        withPieces(R"({"type": "TW", "at": [100, 200, 0], "flipDriveBox": true})"), testCatalog());
    REQUIRE(r.ok());
    const Layout& l = r.map->layout;
    requireNear(driveBoxPose(l, DriveBoxRef{0, 0})->centre, {150, 170});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 0})->towardTrack, {0, 1});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 1})->centre, {150, 230});
    requireNear(driveBoxPose(l, DriveBoxRef{0, 1})->towardTrack, {0, -1});
    REQUIRE(driveBoxAt(l, {150, 170}, 0) == DriveBoxRef{0, 0});  // the left box, now below
}
