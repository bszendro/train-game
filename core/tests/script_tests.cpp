#include <catch2/catch_test_macros.hpp>

#include "train/script.hpp"

using namespace train;

TEST_CASE("wait N parses to a Wait command") {
    auto result = parseScript("wait 30");
    REQUIRE(result.ok());
    REQUIRE(result.commands.size() == 1);
    REQUIRE(std::get<Wait>(result.commands[0]).frames == 30);
}
