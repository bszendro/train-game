#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_predicate.hpp>

#include <cmath>
#include <limits>

#include "tolerance.hpp"
#include "train/exact_number.hpp"

using namespace train;
using train::testing::kTolerance;
using Catch::Matchers::WithinAbs;

namespace {
ExactNumber E(std::int64_t a, std::int64_t b = 0, std::int64_t c = 0, std::int64_t d = 0) {
    return ExactNumber::fromEighths(a, b, c, d);
}
const ExactNumber kSqrt3 = E(0, 0, 8);
const ExactNumber kSqrt2 = E(0, 8);
}  // namespace

TEST_CASE("a number is four coefficients in eighths of a millimetre") {
    REQUIRE(ExactNumber::fromMm(250).eighths() == std::array<std::int64_t, 4>{2000, 0, 0, 0});
    REQUIRE(E(1, 2, 3, 4).eighths() == std::array<std::int64_t, 4>{1, 2, 3, 4});
}

TEST_CASE("addition, subtraction and negation are exact") {
    REQUIRE(E(1, 2, 3, 4) + E(10, 20, 30, 40) == E(11, 22, 33, 44));
    REQUIRE(E(10, 20, 30, 40) - E(1, 2, 3, 4) == E(9, 18, 27, 36));
    REQUIRE(-E(1, -2, 0, 4) == E(-1, 2, 0, -4));
}

TEST_CASE("multiplication follows sqrt2*sqrt2 = 2, sqrt3*sqrt3 = 3, sqrt2*sqrt3 = sqrt6") {
    REQUIRE(kSqrt2 * kSqrt2 == ExactNumber::fromMm(2));
    REQUIRE(kSqrt3 * kSqrt3 == ExactNumber::fromEighths(24));
    REQUIRE(kSqrt2 * kSqrt3 == E(0, 0, 0, 8));
    REQUIRE(E(0, 0, 0, 8) * E(0, 0, 0, 8) == E(48));
}

TEST_CASE("a product that leaves the 1/8 grid is an error") {
    // (1/8) * (1/8) = 1/64 mm
    REQUIRE_THROWS_MATCHES(E(1) * E(1), ExactError,
        Catch::Matchers::Predicate<ExactError>([](const ExactError& e) { return e.kind == ExactError::Kind::OffGrid; }));
}

TEST_CASE("overflow is reported, never wrapped") {
    const auto big = std::numeric_limits<std::int64_t>::max();
    auto isOverflow = Catch::Matchers::Predicate<ExactError>(
        [](const ExactError& e) { return e.kind == ExactError::Kind::Overflow; });
    REQUIRE_THROWS_MATCHES(E(big) + E(1), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(-big) - E(2), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(big) * E(16), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(-E(std::numeric_limits<std::int64_t>::min()), ExactError, isOverflow);
}

TEST_CASE("equality compares coefficients") {
    REQUIRE(E(1, 0, 0, 0) == E(1));
    REQUIRE_FALSE(E(0, 8) == E(0, 0, 8));
    REQUIRE_FALSE(E(0, 0, 0, 8) == E(0, 8) * E(0, 0, 8) + E(1));
}

TEST_CASE("conversion to double") {
    REQUIRE_THAT(E(0, 0, 8).toDouble(), WithinAbs(std::sqrt(3.0), kTolerance));
    REQUIRE_THAT((ExactNumber::fromMm(500) - ExactNumber::fromMm(250) * kSqrt3).toDouble(),
                 WithinAbs(500 - 250 * std::sqrt(3.0), kTolerance));
}

TEST_CASE("division multiplies by the conjugates, so a quotient on the grid is exact") {
    ExactNumber D = ExactNumber::fromMm(500) - ExactNumber::fromMm(250) * kSqrt3;
    REQUIRE(D / ExactNumber::fromMm(2) == E(2000, 0, -1000));          // 250 - 125 sqrt3
    REQUIRE((D * kSqrt3) / kSqrt3 == D);
    // 1/(2 - sqrt3) = 2 + sqrt3, so 125/(2 - sqrt3) = 250 + 125 sqrt3
    REQUIRE(ExactNumber::fromMm(125) / (ExactNumber::fromMm(2) - kSqrt3) == E(2000, 0, 1000));
}

TEST_CASE("a quotient off the grid, or division by zero, is an error") {
    auto kind = [](ExactError::Kind k) {
        return Catch::Matchers::Predicate<ExactError>([k](const ExactError& e) { return e.kind == k; });
    };
    REQUIRE_THROWS_MATCHES(ExactNumber::fromMm(1) / ExactNumber::fromMm(3), ExactError, kind(ExactError::Kind::OffGrid));
    REQUIRE_THROWS_MATCHES(ExactNumber::fromMm(1) / kSqrt3, ExactError, kind(ExactError::Kind::OffGrid));
    REQUIRE_THROWS_MATCHES(ExactNumber::fromMm(1) / ExactNumber(), ExactError, kind(ExactError::Kind::DivideByZero));
}

TEST_CASE("overflow at the int64 edges, in every operation") {
    const auto big = std::numeric_limits<std::int64_t>::max();
    const auto small = std::numeric_limits<std::int64_t>::min();
    auto isOverflow = Catch::Matchers::Predicate<ExactError>(
        [](const ExactError& e) { return e.kind == ExactError::Kind::Overflow; });
    REQUIRE_THROWS_MATCHES(E(small) + E(-1), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(small) - E(1), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(0) - E(small), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(ExactNumber::fromMm(big), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(ExactNumber::fromMm(small), ExactError, isOverflow);
    // 2^32 * 2^32 raw, and its negative-operand twins
    const std::int64_t p32 = std::int64_t{1} << 32;
    REQUIRE_THROWS_MATCHES(E(p32) * E(p32), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(-p32) * E(p32), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(small) * E(-1), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(-1) * E(small), ExactError, isOverflow);
    REQUIRE_THROWS_MATCHES(E(small) * E(small), ExactError, isOverflow);
    // a product that still fits is exact, at the other end of the range
    const std::int64_t p28 = std::int64_t{1} << 28;
    REQUIRE(E(p28) * E(8) == E(p28));
    // the quotient's scaling by 8 overflows
    REQUIRE_THROWS_MATCHES(E(big / 4) / E(8), ExactError, isOverflow);
}

TEST_CASE("division by a negative number") {
    REQUIRE(ExactNumber::fromMm(4) / ExactNumber::fromMm(-2) == ExactNumber::fromMm(-2));
    REQUIRE(ExactNumber::fromMm(-4) / ExactNumber::fromMm(-2) == ExactNumber::fromMm(2));
    REQUIRE(ExactNumber::fromMm(-4) / ExactNumber::fromMm(2) == ExactNumber::fromMm(-2));
    REQUIRE(ExactNumber::fromMm(125) / -(ExactNumber::fromMm(2) - kSqrt3) == E(-2000, 0, -1000));
    REQUIRE(ExactNumber() / ExactNumber::fromMm(-3) == ExactNumber());
}
