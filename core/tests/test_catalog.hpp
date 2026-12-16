#pragma once
// The shared test catalog: S100, C90, LC (line then arc) the fake switches SW, TS, TSm and TW, and the buffer stop BS. Round numbers, written by hand.
#include <numbers>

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

}  // namespace train::testing
