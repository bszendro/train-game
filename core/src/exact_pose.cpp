#include "train/exact_pose.hpp"

namespace train {

namespace {
int wrapHeading(int h) { return ((h % kHeadings) + kHeadings) % kHeadings; }
}  // namespace

ExactVec operator+(const ExactVec& a, const ExactVec& b) { return {a.x + b.x, a.y + b.y}; }
ExactVec operator-(const ExactVec& a, const ExactVec& b) { return {a.x - b.x, a.y - b.y}; }

ExactVec rotate(int k, const ExactVec& v) {
    ExactNumber c = exactCos(k);
    ExactNumber s = exactSin(k);
    return {rotatedComponent(v.x, c, v.y, s), rotatedComponent(v.y, c, -v.x, s)};
}

ExactPose::ExactPose(ExactVec position, int heading) : position(position), heading(wrapHeading(heading)) {}

ExactPlacement attachJoint(const ExactPose& local, const ExactPose& placed) {
    int k = wrapHeading(placed.heading + kHalfTurn - local.heading);
    return {placed.position - rotate(k, local.position), k};
}

ExactPose placedJoint(const ExactPlacement& placement, const ExactPose& local) {
    return {placement.position + rotate(placement.rotation, local.position), local.heading + placement.rotation};
}

bool connectsExactly(const ExactPose& a, const ExactPose& b) {
    return a.position == b.position && wrapHeading(a.heading + kHalfTurn) == b.heading;
}

}  // namespace train
