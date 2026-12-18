#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>
#include <vector>

#include "tolerance.hpp"
#include "train/exact_pose.hpp"

using namespace train;
using namespace train::testing;

namespace {
ExactNumber E(std::int64_t a, std::int64_t b = 0, std::int64_t c = 0, std::int64_t d = 0) {
    return ExactNumber::fromEighths(a, b, c, d);
}
ExactNumber mm(std::int64_t v) { return ExactNumber::fromMm(v); }
const ExactNumber kOne = mm(1);

// The spec's table (spec.md, Piece types): joint positions in eighths, heading out. Local frame, A at the origin.
struct Joint {
    const char* name;
    ExactPose pose;
};
ExactPose J(ExactNumber x, ExactNumber y, int h) { return ExactPose({x, y}, h); }

const ExactNumber kH = E(2000, 0, -1000);  // h = 250 - 125 sqrt3
const ExactNumber kR1Y30 = E(2852, 0, -1426);

std::vector<ExactPose> specJoints() {
    ExactNumber r1x = E(1426);  // 713/4
    return {
        J(mm(0), mm(0), 12), J(mm(250), mm(0), 0),                                  // G250
        J(r1x, kR1Y30, 2),                                                          // R1-30
        J(E(0, -713, 0, 713), E(2852, -713, 0, -713), 1),                           // R1-15
        J(E(3426, 0, -1000), E(9852, 0, -5426), 2),                                 // R2-30
        J(E(0, -3213, 0, 2213), E(6852, -213, -2000, -1213), 1),                    // R2-15
        J(mm(250), kH, 1), J(mm(250), -kH, -1),                                     // counter curves, switches
        J(mm(0), -kH, 13), J(mm(250), kH, 1),                                       // DKW15 C, D
        J(E(1426 + 4000, 0, -2000), kR1Y30, 2),                                     // BW30L C: B + (D, 0)
        J(E(1426 + 4000, 0, -2000), -kR1Y30, -2),                                   // BW30R C
        J(r1x, -kR1Y30, -2),                                                        // BW30R B
    };
}
}  // namespace

TEST_CASE("cos and sin of every multiple of 15 degrees are exact constants close to the real values") {
    for (int k = -30; k <= 30; ++k) {
        double a = k * std::numbers::pi / 12;
        REQUIRE(std::abs(exactCos(k).toDouble() - std::cos(a)) < kTolerance);
        REQUIRE(std::abs(exactSin(k).toDouble() - std::sin(a)) < kTolerance);
    }
}

TEST_CASE("the constants agree with each other exactly") {
    for (int k = 0; k < kHeadings; ++k)
        REQUIRE(exactCos(k) * exactCos(k) + exactSin(k) * exactSin(k) == kOne);
    REQUIRE(exactCos(6) == ExactNumber());
    REQUIRE(exactSin(6) == kOne);
    REQUIRE(exactCos(4) * mm(2) == kOne);   // cos 60 = 1/2
    REQUIRE(exactCos(24) == kOne);
    REQUIRE(exactCos(12) == -kOne);
    // cos 15 = (sqrt6 + sqrt2)/4, sin 15 = (sqrt6 - sqrt2)/4
    REQUIRE(exactCos(1) == E(0, 2, 0, 2));
    REQUIRE(exactSin(1) == E(0, -2, 0, 2));
}

TEST_CASE("addition of cos(a)cos(b) - sin(a)sin(b) gives cos(a+b)") {
    for (int a = 0; a < kHeadings; ++a)
        for (int b = 0; b < kHeadings; ++b)
            REQUIRE(rotate(b, rotate(a, ExactVec{kOne, ExactNumber()})) == (ExactVec{exactCos(a + b), exactSin(a + b)}));
}

TEST_CASE("rotating a vector by k * 15 degrees is exact") {
    ExactVec v{mm(250), mm(0)};
    REQUIRE(rotate(0, v) == v);
    REQUIRE(rotate(6, v) == (ExactVec{mm(0), mm(250)}));
    REQUIRE(rotate(12, v) == (ExactVec{mm(-250), mm(0)}));
    REQUIRE(rotate(-6, v) == (ExactVec{mm(0), mm(-250)}));
    REQUIRE(rotate(2, v) == (ExactVec{E(0, 0, 1000), mm(125)}));  // 250 cos 30 = 125 sqrt3
    requireNear(rotate(5, ExactVec{mm(100), mm(30)}).toVec2(),
                {100 * std::cos(5 * std::numbers::pi / 12) - 30 * std::sin(5 * std::numbers::pi / 12),
                 100 * std::sin(5 * std::numbers::pi / 12) + 30 * std::cos(5 * std::numbers::pi / 12)});
}

TEST_CASE("a pose's heading is normalised into 0..23") {
    REQUIRE(ExactPose({}, 25).heading == 1);
    REQUIRE(ExactPose({}, -1).heading == 23);
}

TEST_CASE("attaching a joint to a placed joint gives the piece's exact rotation and position") {
    // A straight's B joint (250, 0) pointing east, attached to a placed joint at (1000, 0) pointing east:
    // the piece's own A joint (heading 12) faces back along it.
    ExactPose placed({mm(1000), mm(0)}, 0);
    ExactPose a({mm(0), mm(0)}, 12);
    ExactPlacement p = attachJoint(a, placed);
    REQUIRE(p.rotation == 0);
    REQUIRE(p.position == (ExactVec{mm(1000), mm(0)}));
    REQUIRE(connectsExactly(placedJoint(p, a), placed));
    // Attach by B instead: the straight turns half a turn and A lies 250 further on.
    ExactPose b({mm(250), mm(0)}, 0);
    ExactPlacement q = attachJoint(b, placed);
    REQUIRE(q.rotation == 12);
    REQUIRE(placedJoint(q, a).position == (ExactVec{mm(1250), mm(0)}));
}

TEST_CASE("the prototype's known values come out exactly") {
    // D = 500 - 250 sqrt3 = 2h; R2 = R1 + D = 1713/2 - 250 sqrt3
    ExactNumber h = mm(125) * (mm(2) - E(0, 0, 8));
    REQUIRE(h == E(2000, 0, -1000));
    ExactNumber D = h * mm(2);
    REQUIRE(D == E(4000, 0, -2000));
    REQUIRE(E(2852) + D == E(6852, 0, -2000));
    // R1-30 B, from the spec: (713/4, 713/2 - (713/4) sqrt3): rotating R1 (0, R1)... check by
    // r sin 30, r - r cos 30.
    ExactNumber r1 = E(2852);
    REQUIRE(r1 * exactSin(2) == E(1426));
    REQUIRE(r1 - r1 * exactCos(2) == E(2852, 0, -1426));
}

TEST_CASE("every spec joint, turned to each of the 24 headings, stays on the 1/8 grid") {
    // The exact types hold only 1/8 coefficients, so an off-grid result would throw.
    for (const ExactPose& j : specJoints())
        for (int k = 0; k < kHeadings; ++k) {
            ExactVec r;
            REQUIRE_NOTHROW(r = rotate(k, j.position));
            // And turning back gives the joint again, exactly.
            REQUIRE(rotate(-k, r) == j.position);
        }
}

TEST_CASE("a placed joint is the anchor plus the rotated local vector, whatever the rotation") {
    ExactPose c({E(1426 + 4000, 0, -2000), kR1Y30}, 2);
    for (int k = 0; k < kHeadings; ++k) {
        ExactPlacement pl{ExactVec{mm(10), mm(-20)}, k};
        ExactPose w = placedJoint(pl, c);
        REQUIRE(w.heading == (2 + k) % kHeadings);
        REQUIRE(w.position == (ExactVec{mm(10), mm(-20)} + rotate(k, c.position)));
    }
}
