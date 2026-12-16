#include "train/script.hpp"

#include <cctype>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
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

// strtod rather than floating-point from_chars: libc++ on older AppleClang lacks the latter.
std::optional<double> parseNumber(const std::string& text) {
    if (text.empty() || std::isspace(static_cast<unsigned char>(text[0]))) return std::nullopt;
    char* end = nullptr;
    errno = 0;
    const double value = std::strtod(text.c_str(), &end);
    if (end != text.c_str() + text.size() || errno == ERANGE || !std::isfinite(value))
        return std::nullopt;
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
    if (name == "keydown" || name == "keyup") {
        if (!needArgs(1)) return std::nullopt;
        if (name == "keydown") return KeyDown{words[1]};
        return KeyUp{words[1]};
    }
    if (name == "dump") {
        if (!needArgs(1)) return std::nullopt;
        return Dump{words[1]};
    }
    if (name == "scroll") {
        if (!needArgs(2)) return std::nullopt;
        auto dx = parseNumber(words[1]);
        auto dy = parseNumber(words[2]);
        if (!dx || !dy) {
            error = "'scroll' needs two numbers, got '" + words[1] + "' '" + words[2] + "'";
            return std::nullopt;
        }
        return Scroll{*dx, *dy};
    }
    if (name == "click") {
        if (!needArgs(2)) return std::nullopt;
        auto x = parseNumber(words[1]);
        auto y = parseNumber(words[2]);
        if (!x || !y) {
            error = "'click' needs two numbers, got '" + words[1] + "' '" + words[2] + "'";
            return std::nullopt;
        }
        return Click{*x, *y};
    }
    if (name == "shot") {
        if (args != 1 && args != 5) {
            error = "'shot' takes a file and optionally x y w h, got " + std::to_string(args) +
                    " argument(s)";
            return std::nullopt;
        }
        if (args == 1) return Shot{words[1], std::nullopt};
        std::optional<int> v[4];
        for (int i = 0; i < 4; ++i) v[i] = parseCount(words[2 + i]);
        if (!v[0] || !v[1] || !v[2] || !v[3] || *v[2] == 0 || *v[3] == 0) {
            error = "'shot' region needs whole numbers x y w h with w and h above 0";
            return std::nullopt;
        }
        return Shot{words[1], Region{*v[0], *v[1], *v[2], *v[3]}};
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
