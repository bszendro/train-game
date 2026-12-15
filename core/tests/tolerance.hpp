#pragma once
// Tolerance helpers: absolute 1e-6 (mm and radians), angle differences wrapped into (-pi, pi].
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>
#include <numbers>

#include "train/geometry.hpp"

namespace train::testing {

inline constexpr double kTolerance = 1e-6;

inline double wrapAngle(double a) {
    constexpr double pi = std::numbers::pi;
    a = std::fmod(a, 2 * pi);
    if (a <= -pi) a += 2 * pi;
    if (a > pi) a -= 2 * pi;
    return a;
}

inline void requireNear(Vec2 actual, Vec2 expected) {
    REQUIRE_THAT(actual.x, Catch::Matchers::WithinAbs(expected.x, kTolerance));
    REQUIRE_THAT(actual.y, Catch::Matchers::WithinAbs(expected.y, kTolerance));
}

inline void requireSameAngle(double actual, double expected) {
    REQUIRE_THAT(wrapAngle(actual - expected), Catch::Matchers::WithinAbs(0.0, kTolerance));
}

}  // namespace train::testing
