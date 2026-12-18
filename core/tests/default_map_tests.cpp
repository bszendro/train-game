// The shipped default GameMap (gamemaps/default.json) and the Fleischmann one beside it: both load.
#include <catch2/catch_test_macros.hpp>

#include <string>

#include "train/gamemap.hpp"

using namespace train;

TEST_CASE("the default GameMap loads: 75 exact pieces and a train") {
    const LoadResult r = loadGameMapFile(std::string(GAMEMAPS_DIR) + "/default.json");
    INFO(r.error);
    REQUIRE(r.ok());
    CHECK(r.map->layout.pieces().size() == 75);
    CHECK(r.map->train.has_value());
}

TEST_CASE("the Fleischmann default GameMap still loads") {
    const LoadResult r = loadGameMapFile(std::string(GAMEMAPS_DIR) + "/fleischmann-default.json");
    INFO(r.error);
    CHECK(r.ok());
}
