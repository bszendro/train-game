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
struct Key { std::string name; };

using Command = std::variant<Wait, Key>;

struct ParseResult {
    std::vector<Command> commands;
    std::string error;  // empty on success
    bool ok() const { return error.empty(); }
};

ParseResult parseScript(std::string_view script);

}  // namespace train
