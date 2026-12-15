#include "train/script.hpp"

#include <charconv>
#include <sstream>

namespace train {

namespace {

std::vector<std::string> splitWords(std::string_view text) {
    std::vector<std::string> words;
    std::istringstream in{std::string(text)};
    for (std::string w; in >> w;) words.push_back(w);
    return words;
}

// Whole-string non-negative integer.
std::optional<int> parseCount(const std::string& text) {
    int value = 0;
    const char* end = text.data() + text.size();
    auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end || value < 0) return std::nullopt;
    return value;
}

// Returns a command, or sets `error`.
std::optional<Command> parseCommand(const std::vector<std::string>& words, std::string& error) {
    const std::string& name = words[0];
    const std::size_t args = words.size() - 1;
    auto needArgs = [&](std::size_t n) {
        if (args == n) return true;
        error = "'" + name + "' takes " + std::to_string(n) + " argument(s), got " +
                std::to_string(args);
        return false;
    };
    if (name == "wait") {
        if (!needArgs(1)) return std::nullopt;
        auto frames = parseCount(words[1]);
        if (!frames) {
            error = "'wait' needs a whole number of frames, got '" + words[1] + "'";
            return std::nullopt;
        }
        return Wait{*frames};
    }
    if (name == "key") {
        if (!needArgs(1)) return std::nullopt;
        return Key{words[1]};
    }
    error = "unknown command '" + name + "'";
    return std::nullopt;
}

}  // namespace

ParseResult parseScript(std::string_view script) {
    ParseResult result;
    std::size_t start = 0;
    while (start <= script.size()) {
        std::size_t end = script.find(';', start);
        if (end == std::string_view::npos) end = script.size();
        auto words = splitWords(script.substr(start, end - start));
        if (!words.empty()) {
            auto command = parseCommand(words, result.error);
            if (!command) {
                result.commands.clear();
                return result;
            }
            result.commands.push_back(*command);
        }
        start = end + 1;
    }
    return result;
}

}  // namespace train
