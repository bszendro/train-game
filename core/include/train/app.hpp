#pragma once
#include <cstdint>

namespace train {

// One shared title: window title and (later) the menu title.
inline constexpr const char* kWindowTitle = "Model Train";
inline constexpr int kDefaultWindowWidth = 1280;
inline constexpr int kDefaultWindowHeight = 800;

struct Rgb {
    std::uint8_t r, g, b;
};
inline constexpr Rgb kFeltGreen{74, 102, 62};

}  // namespace train
