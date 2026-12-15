#include <catch2/catch_test_macros.hpp>

#include "train/script.hpp"

using namespace train;

TEST_CASE("wait N parses to a Wait command") {
    auto result = parseScript("wait 30");
    REQUIRE(result.ok());
    REQUIRE(result.commands.size() == 1);
    REQUIRE(std::get<Wait>(result.commands[0]).frames == 30);
}

TEST_CASE("commands are separated by semicolons and run in order, whitespace ignored") {
    auto result = parseScript("  wait 30 ;key   Return;wait 120;  ");
    REQUIRE(result.ok());
    REQUIRE(result.commands.size() == 3);
    REQUIRE(std::get<Wait>(result.commands[0]).frames == 30);
    REQUIRE(std::get<Key>(result.commands[1]).name == "Return");
    REQUIRE(std::get<Wait>(result.commands[2]).frames == 120);
}

TEST_CASE("an unknown command is an error that names it") {
    auto result = parseScript("wait 3; jump 5");
    REQUIRE_FALSE(result.ok());
    REQUIRE(result.error.find("jump") != std::string::npos);
}

TEST_CASE("wrong argument count is an error") {
    REQUIRE_FALSE(parseScript("wait").ok());
    REQUIRE_FALSE(parseScript("wait 1 2").ok());
    REQUIRE_FALSE(parseScript("key").ok());
    REQUIRE_FALSE(parseScript("key Return Escape").ok());
}

TEST_CASE("a bad number is an error") {
    REQUIRE_FALSE(parseScript("wait abc").ok());
    REQUIRE_FALSE(parseScript("wait 12x").ok());
    REQUIRE_FALSE(parseScript("wait -5").ok());
    REQUIRE_FALSE(parseScript("wait 1.5").ok());
}
