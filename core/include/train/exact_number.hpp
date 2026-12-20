#pragma once
// Exact numbers for the exact track system: a + b*sqrt2 + c*sqrt3 + d*sqrt6, stored as four
// integer coefficients in eighths of a millimetre. Kept apart from the shared geometry types.
#include <array>
#include <cstdint>
#include <stdexcept>

namespace train {

class ExactError : public std::runtime_error {
public:
    enum class Kind { Overflow, DivideByZero, OffGrid };
    ExactError(Kind kind, const char* what) : std::runtime_error(what), kind(kind) {}
    Kind kind;
};

class ExactNumber {
public:
    static constexpr std::int64_t kDenominator = 8;

    ExactNumber() = default;
    static ExactNumber fromEighths(std::int64_t a, std::int64_t b = 0, std::int64_t c = 0, std::int64_t d = 0);
    static ExactNumber fromMm(std::int64_t mm);

    // Coefficients of 1, sqrt2, sqrt3, sqrt6, in eighths.
    const std::array<std::int64_t, 4>& eighths() const { return c_; }

    ExactNumber operator-() const;
    friend ExactNumber operator+(const ExactNumber& x, const ExactNumber& y);
    friend ExactNumber operator-(const ExactNumber& x, const ExactNumber& y);
    friend ExactNumber operator*(const ExactNumber& x, const ExactNumber& y);
    friend ExactNumber operator/(const ExactNumber& x, const ExactNumber& y);
    friend bool operator==(const ExactNumber& x, const ExactNumber& y) { return x.c_ == y.c_; }

    double toDouble() const;

private:
    std::array<std::int64_t, 4> c_{};
    friend ExactNumber rotatedComponent(const ExactNumber&, const ExactNumber&, const ExactNumber&,
                                        const ExactNumber&);
};

// cos and sin of k * 15 degrees, any integer k.
ExactNumber exactCos(int k);
ExactNumber exactSin(int k);

// x*cx - y*sy, with the grid check applied once to the whole sum (a rotation's terms need not
// be on the grid one by one).
ExactNumber rotatedComponent(const ExactNumber& x, const ExactNumber& cx, const ExactNumber& y,
                             const ExactNumber& sy);

}  // namespace train
