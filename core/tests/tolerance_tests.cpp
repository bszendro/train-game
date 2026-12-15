#include "tolerance.hpp"

using namespace train;
using namespace train::testing;

TEST_CASE("wrapAngle maps into (-pi, pi]") {
    requireSameAngle(wrapAngle(3 * std::numbers::pi), std::numbers::pi);
    REQUIRE_THAT(wrapAngle(-std::numbers::pi), Catch::Matchers::WithinAbs(std::numbers::pi, kTolerance));
}

TEST_CASE("requireSameAngle treats angles modulo 2 pi as equal") {
    requireSameAngle(0.1, 0.1 + 2 * std::numbers::pi);
}

TEST_CASE("requireNear compares points within tolerance") {
    requireNear({1.0, 2.0}, {1.0 + 1e-7, 2.0 - 1e-7});
}
