#include "train/exact_number.hpp"

#include <cmath>
#include <limits>

namespace train {

namespace {

using Coef = std::array<std::int64_t, 4>;
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

[[noreturn]] void overflow() { throw ExactError(ExactError::Kind::Overflow, "exact number overflow"); }

std::int64_t add(std::int64_t a, std::int64_t b) {
    if ((b > 0 && a > kMax - b) || (b < 0 && a < kMin - b)) overflow();
    return a + b;
}

std::int64_t neg(std::int64_t a) {
    if (a == kMin) overflow();
    return -a;
}

std::int64_t mul(std::int64_t a, std::int64_t b) {
    if (a == 0 || b == 0) return 0;
    if ((a == -1 && b == kMin) || (b == -1 && a == kMin)) overflow();
    std::int64_t r = a * b;  // overflow is checked by division below, after excluding the min cases
    if (r / b != a) overflow();
    return r;
}

// The field product of two coefficient vectors, with no scaling.
Coef mulRaw(const Coef& x, const Coef& y) {
    auto [a1, b1, c1, d1] = x;
    auto [a2, b2, c2, d2] = y;
    auto sum = [](std::initializer_list<std::int64_t> terms) {
        std::int64_t s = 0;
        for (auto t : terms) s = add(s, t);
        return s;
    };
    return {
        sum({mul(a1, a2), mul(2, mul(b1, b2)), mul(3, mul(c1, c2)), mul(6, mul(d1, d2))}),
        sum({mul(a1, b2), mul(b1, a2), mul(3, mul(c1, d2)), mul(3, mul(d1, c2))}),
        sum({mul(a1, c2), mul(c1, a2), mul(2, mul(b1, d2)), mul(2, mul(d1, b2))}),
        sum({mul(a1, d2), mul(d1, a2), mul(b1, c2), mul(c1, b2)}),
    };
}

// Raw coefficients of a product of two numbers in eighths carry a factor 8*8; divide by 8 to
// get back to eighths, which must be exact.
ExactNumber fromRawProduct(const Coef& raw) {
    Coef out{};
    for (int i = 0; i < 4; ++i) {
        if (raw[i] % ExactNumber::kDenominator != 0)
            throw ExactError(ExactError::Kind::OffGrid, "exact result is off the 1/8 grid");
        out[i] = raw[i] / ExactNumber::kDenominator;
    }
    return ExactNumber::fromEighths(out[0], out[1], out[2], out[3]);
}

Coef conjugate(const Coef& x, int s2, int s3) { return {x[0], x[1] * s2, x[2] * s3, x[3] * s2 * s3}; }

// cos(k * 15 deg) and sin(k * 15 deg) for k = 0..23, in eighths. Every value has quarters at most.
// cos 15 = (sqrt6 + sqrt2)/4, sin 15 = (sqrt6 - sqrt2)/4; the rest follow by symmetry.
struct Trig {
    Coef cos, sin;
};

Trig trigOf(int k) {
    // Values for 0..6 (0 to 90 degrees): {a, b, c, d} in eighths.
    static const Coef c0[7] = {{8, 0, 0, 0}, {0, 2, 0, 2}, {0, 0, 4, 0}, {0, 4, 0, 0},
                               {4, 0, 0, 0}, {0, -2, 0, 2}, {0, 0, 0, 0}};
    // sin k*15 = cos (6-k)*15
    k = ((k % 24) + 24) % 24;
    auto cosQ = [&](int q) -> Coef {  // cos for any q by quadrant folding
        q = ((q % 24) + 24) % 24;
        int sign = 1;
        if (q > 12) q = 24 - q;
        if (q > 6) {
            q = 12 - q;
            sign = -1;
        }
        Coef r = c0[q];
        for (auto& v : r) v *= sign;
        return r;
    };
    return {cosQ(k), cosQ(6 - k)};
}

}  // namespace

ExactNumber ExactNumber::fromEighths(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d) {
    ExactNumber n;
    n.c_ = {a, b, c, d};
    return n;
}

ExactNumber ExactNumber::fromMm(std::int64_t mm) { return fromEighths(mul(mm, kDenominator)); }

ExactNumber ExactNumber::operator-() const {
    return fromEighths(neg(c_[0]), neg(c_[1]), neg(c_[2]), neg(c_[3]));
}

ExactNumber operator+(const ExactNumber& x, const ExactNumber& y) {
    return ExactNumber::fromEighths(add(x.c_[0], y.c_[0]), add(x.c_[1], y.c_[1]), add(x.c_[2], y.c_[2]),
                                    add(x.c_[3], y.c_[3]));
}

ExactNumber operator-(const ExactNumber& x, const ExactNumber& y) { return x + (-y); }

ExactNumber operator*(const ExactNumber& x, const ExactNumber& y) { return fromRawProduct(mulRaw(x.c_, y.c_)); }

ExactNumber operator/(const ExactNumber& x, const ExactNumber& y) {
    if (y.c_ == Coef{}) throw ExactError(ExactError::Kind::DivideByZero, "exact division by zero");
    // x/y = x * (c1 c2 c3) / (y c1 c2 c3), the denominator being rational. Both are in eighths, so
    // the eighths cancel: the quotient's coefficients in eighths are 8 * X * conj / n.
    Coef conj = mulRaw(mulRaw(conjugate(y.c_, -1, 1), conjugate(y.c_, 1, -1)), conjugate(y.c_, -1, -1));
    std::int64_t n = mulRaw(y.c_, conj)[0];
    Coef num = mulRaw(x.c_, conj);
    Coef out{};
    for (int i = 0; i < 4; ++i) {
        std::int64_t scaled = mul(num[i], ExactNumber::kDenominator);
        if (scaled % n != 0) throw ExactError(ExactError::Kind::OffGrid, "exact quotient is off the 1/8 grid");
        out[i] = scaled / n;
    }
    return ExactNumber::fromEighths(out[0], out[1], out[2], out[3]);
}

double ExactNumber::toDouble() const {
    return (static_cast<double>(c_[0]) + static_cast<double>(c_[1]) * std::sqrt(2.0) +
            static_cast<double>(c_[2]) * std::sqrt(3.0) + static_cast<double>(c_[3]) * std::sqrt(6.0)) /
           kDenominator;
}

ExactNumber exactCos(int k) {
    Coef c = trigOf(k).cos;
    return ExactNumber::fromEighths(c[0], c[1], c[2], c[3]);
}

ExactNumber exactSin(int k) {
    Coef c = trigOf(k).sin;
    return ExactNumber::fromEighths(c[0], c[1], c[2], c[3]);
}

ExactNumber rotatedComponent(const ExactNumber& x, const ExactNumber& cx, const ExactNumber& y,
                             const ExactNumber& sy) {
    Coef p = mulRaw(x.c_, cx.c_);
    Coef q = mulRaw(y.c_, sy.c_);
    Coef r{};
    for (int i = 0; i < 4; ++i) r[i] = add(p[i], neg(q[i]));
    return fromRawProduct(r);
}

}  // namespace train
