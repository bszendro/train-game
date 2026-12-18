#pragma once

#include <numbers>

namespace train {

inline constexpr double kPi = std::numbers::pi;

struct Vec2 {
    double x = 0;
    double y = 0;
};

}  // namespace train
