#pragma once
// The --script parser: "wait 30; key Return; shot a.png" -> list of commands.
// Key-name -> SDL mapping and running the commands stay in the game.
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace train {

struct Wait { int frames; };
struct Key { std::string name; };      // press and release
struct KeyDown { std::string name; };
struct KeyUp { std::string name; };
struct Scroll { double dx; double dy; };
struct Click { double x; double y; };  // left button, window points
struct Region { int x; int y; int w; int h; };
struct Shot { std::string file; std::optional<Region> region; };
struct Dump { std::string file; };

using Command = std::variant<Wait, Key, KeyDown, KeyUp, Scroll, Click, Shot, Dump>;

struct ParseResult {
    std::vector<Command> commands;
    std::string error;  // empty on success
    bool ok() const { return error.empty(); }
};

ParseResult parseScript(std::string_view script);

}  // namespace train
