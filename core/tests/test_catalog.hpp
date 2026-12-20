#pragma once
// The shared test catalog: S100, C90, LC (line then arc) the fake switches SW, TS, TSm and TW, and the buffer stop BS. Round numbers, written by hand.
#include <numbers>

#include "train/exact_number.hpp"
#include "train/exact_pose.hpp"
#include "train/piece_type.hpp"

namespace train::testing {

inline PieceType makeS100() {
    PieceType t;
    t.id = "S100";
    t.joints = {{{0, 0}, std::numbers::pi}, {{100, 0}, 0}};
    t.addPath(0, 1, Path::line({0, 0}, {100, 0}));
    t.states = {State{{1, 0}}};
    return t;
}

// r = 100, 90 degrees, turning left from A to B.
inline PieceType makeC90() {
    constexpr double pi = std::numbers::pi;
    PieceType t;
    t.id = "C90";
    t.joints = {{{0, 0}, pi}, {{100, 100}, pi / 2}};
    t.addPath(0, 1, Path::arc({0, 100}, 100, -pi / 2, pi / 2));
    t.states = {State{{1, 0}}};
    return t;
}

// A two-segment path: a 50 mm line, then r = 100, 90 degrees, turning left, tangent to it.
inline PieceType makeLC() {
    constexpr double pi = std::numbers::pi;
    PieceType t;
    t.id = "LC";
    t.joints = {{{0, 0}, pi}, {{150, 100}, pi / 2}};
    t.addPath(0, 1, Path{{Segment::line({0, 0}, {50, 0}), Segment::arc({50, 100}, 100, -pi / 2, pi / 2)}});
    t.states = {State{{1, 0}}};
    return t;
}

// Fake switch: three joints, two states. State 1 can't be entered at B.
inline PieceType makeSW() {
    constexpr double pi = std::numbers::pi;
    PieceType t;
    t.id = "SW";
    t.joints = {{{0, 0}, pi}, {{100, 0}, 0}, {{100, 50}, 0}};
    t.addPath(0, 1, Path::line({0, 0}, {100, 0}));
    t.addPath(0, 2, Path::line({0, 0}, {100, 50}));
    t.states = {State{{1, 0, 0}}, State{{2, kDeadEnd, 0}}};
    return t;
}

// Fake switch shaped like the real ones: state 0 routes A -> B, state 1 A -> C, and B and C
// always route to A. Its drive box is at (50, -30), along the x axis, the track to its left.
inline PieceType makeTS() {
    PieceType t = makeSW();
    t.id = "TS";
    t.states = {State{{1, 0, 0}}, State{{2, 0, 0}}};
    t.driveBoxes = {DriveBox{{50, -30}, 0, 1, 30}};
    return t;
}

// TS mirrored: the drive box on the other side of the x axis, the track to its right.
inline PieceType makeTSm() {
    PieceType t = makeTS();
    t.id = "TSm";
    t.driveBoxes = {DriveBox{{50, 30}, 0, -1, 30}};
    return t;
}

// Fake three-way switch: state 0 routes A -> B, 1 A -> C (left), 2 A -> D (right). One drive box
// per side, the left one selecting state 1 and the right one state 2.
inline PieceType makeTW() {
    constexpr double pi = std::numbers::pi;
    PieceType t;
    t.id = "TW";
    t.joints = {{{0, 0}, pi}, {{100, 0}, 0}, {{100, 50}, 0}, {{100, -50}, 0}};
    t.addPath(0, 1, Path::line({0, 0}, {100, 0}));
    t.addPath(0, 2, Path::line({0, 0}, {100, 50}));
    t.addPath(0, 3, Path::line({0, 0}, {100, -50}));
    t.states = {State{{1, 0, 0, 0}}, State{{2, 0, 0, 0}}, State{{3, 0, 0, 0}}};
    t.driveBoxes = {DriveBox{{50, 30}, 0, -1, 30, 1}, DriveBox{{50, -30}, 0, 1, 30, 2}};
    return t;
}

// Fake buffer stop: one joint, no path, so it can't be entered.
inline PieceType makeBS() {
    PieceType t;
    t.id = "BS";
    t.joints = {{{0, 0}, std::numbers::pi}};
    t.states = {State{{kDeadEnd}}};
    return t;
}

inline Catalog testCatalog() {
    Catalog c;
    for (PieceType t : {makeS100(), makeC90(), makeLC(), makeSW(), makeTS(), makeTSm(), makeTW(), makeBS()}) c[t.id] = t;
    return c;
}

// The exact system's test pieces, as joint tables (the exact placer's input) and as a catalog of
// the same joints in double. Round numbers, written by hand:
//   XS  a straight of 250 mm
//   XC  a curve of radius 400 turning left through 30 degrees (twelve close a ring)
//   XD  a curve of radius 400 turning left through 15 degrees (two XD and eleven XC close a ring)
//   XE  as XD, but radius 500 (so a ring made with XE misses by a little)
//   XT  fake switch: A, B straight on, C 100 mm to the left of B, both heading 0
//   XB  buffer stop: joint A only
// The joint table also has the exact joints of testCatalog()'s pieces (S100, C90, LC, SW, TS, TSm,
// TW, BS), and testExactCatalog() has those pieces as they are, paths, states and drive boxes
// included, so loader tests can drive trains and throw switches on an exact map.
inline ExactPose exactRoot() { return ExactPose({ExactNumber(), ExactNumber()}, kHalfTurn); }

inline std::vector<ExactPose> exactCurve(int radiusMm, int k) {
    const ExactNumber r = ExactNumber::fromMm(radiusMm);
    return {exactRoot(), ExactPose({r * exactSin(k), r - r * exactCos(k)}, k)};
}

inline ExactJointTable testExactJoints() {
    ExactJointTable t;
    t["XS"] = {exactRoot(), ExactPose({ExactNumber::fromMm(250), ExactNumber()}, 0)};
    t["XC"] = exactCurve(400, 2);
    t["XD"] = exactCurve(400, 1);
    t["XE"] = exactCurve(500, 1);
    t["XT"] = {exactRoot(), ExactPose({ExactNumber::fromMm(250), ExactNumber()}, 0),
               ExactPose({ExactNumber::fromMm(250), ExactNumber::fromMm(100)}, 0)};
    t["XB"] = {exactRoot()};
    auto at = [](int xMm, int yMm, int heading) {
        return ExactPose({ExactNumber::fromMm(xMm), ExactNumber::fromMm(yMm)}, heading);
    };
    t["S100"] = {exactRoot(), at(100, 0, 0)};
    t["C90"] = {exactRoot(), at(100, 100, 6)};
    t["LC"] = {exactRoot(), at(150, 100, 6)};
    t["SW"] = {exactRoot(), at(100, 0, 0), at(100, 50, 0)};
    t["TS"] = t["SW"];
    t["TSm"] = t["SW"];
    t["TW"] = {exactRoot(), at(100, 0, 0), at(100, 50, 0), at(100, -50, 0)};
    t["BS"] = {exactRoot()};
    return t;
}

inline Catalog testExactCatalog() {
    Catalog c = testCatalog();
    for (const auto& [id, joints] : testExactJoints()) {
        if (c.count(id)) continue;
        PieceType t;
        t.id = id;
        for (const ExactPose& j : joints) t.joints.push_back({j.position.toVec2(), j.heading * kPi / 12});
        t.states = {State{std::vector<int>(joints.size(), kDeadEnd)}};
        c[id] = t;
    }
    return c;
}

}  // namespace train::testing
