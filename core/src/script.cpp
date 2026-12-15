#include "train/script.hpp"

#include <charconv>

namespace train {

ParseResult parseScript(std::string_view script) {
    ParseResult result;
    int frames = 0;
    std::from_chars(script.data() + 5, script.data() + script.size(), frames);
    result.commands.push_back(Wait{frames});
    return result;
}

}  // namespace train
