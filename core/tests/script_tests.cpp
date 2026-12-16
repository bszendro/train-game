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

TEST_CASE("keydown, keyup and dump take one string argument") {
    auto result = parseScript("keydown Right; keyup Right; dump out.txt");
    REQUIRE(result.ok());
    REQUIRE(result.commands.size() == 3);
    REQUIRE(std::get<KeyDown>(result.commands[0]).name == "Right");
    REQUIRE(std::get<KeyUp>(result.commands[1]).name == "Right");
    REQUIRE(std::get<Dump>(result.commands[2]).file == "out.txt");
    REQUIRE_FALSE(parseScript("dump").ok());
    REQUIRE_FALSE(parseScript("keydown").ok());
}

TEST_CASE("scroll takes two fractional numbers") {
    auto result = parseScript("scroll 0.5 -2");
    REQUIRE(result.ok());
    auto s = std::get<Scroll>(result.commands.at(0));
    REQUIRE(s.dx == 0.5);
    REQUIRE(s.dy == -2.0);
    REQUIRE_FALSE(parseScript("scroll 1").ok());
    REQUIRE_FALSE(parseScript("scroll 1 x").ok());
}

TEST_CASE("shot takes a file and an optional region") {
    auto whole = parseScript("shot a.png");
    REQUIRE(whole.ok());
    auto s = std::get<Shot>(whole.commands.at(0));
    REQUIRE(s.file == "a.png");
    REQUIRE_FALSE(s.region.has_value());

    auto part = parseScript("shot b.png 10 20 300 400");
    REQUIRE(part.ok());
    auto r = std::get<Shot>(part.commands.at(0)).region;
    REQUIRE(r.has_value());
    REQUIRE(r->x == 10);
    REQUIRE(r->y == 20);
    REQUIRE(r->w == 300);
    REQUIRE(r->h == 400);

    REQUIRE_FALSE(parseScript("shot").ok());
    REQUIRE_FALSE(parseScript("shot b.png 1 2 3").ok());
    REQUIRE_FALSE(parseScript("shot b.png 1 2 3 x").ok());
    REQUIRE_FALSE(parseScript("shot b.png 1 2 0 4").ok());
}

TEST_CASE("click takes a window point") {
    auto result = parseScript("click 412.5 -3");
    REQUIRE(result.ok());
    auto c = std::get<Click>(result.commands.at(0));
    REQUIRE(c.x == 412.5);
    REQUIRE(c.y == -3.0);
    REQUIRE_FALSE(parseScript("click").ok());
    REQUIRE_FALSE(parseScript("click 1").ok());
    REQUIRE_FALSE(parseScript("click 1 2 3").ok());
    REQUIRE_FALSE(parseScript("click 1 x").ok());
}
