#pragma once
// Exact joint poses for the exact track system: a position in exact numbers plus a heading index
// 0..23 (steps of 15 degrees). Kept apart from the shared geometry types.
#include <map>
#include <string>
#include <vector>

#include "train/exact_number.hpp"
#include "train/geometry.hpp"

namespace train {

constexpr int kHeadings = 24;
constexpr int kHalfTurn = kHeadings / 2;

struct ExactVec {
    ExactNumber x;
    ExactNumber y;
    friend bool operator==(const ExactVec& a, const ExactVec& b) { return a.x == b.x && a.y == b.y; }
    Vec2 toVec2() const { return {x.toDouble(), y.toDouble()}; }
};

ExactVec operator+(const ExactVec& a, const ExactVec& b);
ExactVec operator-(const ExactVec& a, const ExactVec& b);

// Rotate by k * 15 degrees, counter-clockwise, exactly.
ExactVec rotate(int k, const ExactVec& v);

// A joint: where it is, and the heading it points out of its piece, 0..23.
struct ExactPose {
    ExactVec position;
    int heading = 0;
    ExactPose() = default;
    ExactPose(ExactVec position, int heading);
    friend bool operator==(const ExactPose& a, const ExactPose& b) {
        return a.position == b.position && a.heading == b.heading;
    }
};

// Each exact piece type's joints, in the order of PieceType::joints (A first).
using ExactJointTable = std::map<std::string, std::vector<ExactPose>>;

// A piece's place: its rotation (0..23) and where its local origin lies.
struct ExactPlacement {
    ExactVec position;
    int rotation = 0;
};

// The placement that puts the piece's `local` joint on the `placed` joint, facing it.
ExactPlacement attachJoint(const ExactPose& local, const ExactPose& placed);

// A piece's local joint in the world.
ExactPose placedJoint(const ExactPlacement& placement, const ExactPose& local);

// Two joints connect exactly: same position, opposite headings.
bool connectsExactly(const ExactPose& a, const ExactPose& b);

}  // namespace train
