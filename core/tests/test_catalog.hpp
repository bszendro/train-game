#pragma once
// The shared test catalog: S100, C90, LC (line then arc) and the fake switches SW and TS. Round numbers, written by hand.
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
// always route to A.
inline PieceType makeTS() {
    PieceType t = makeSW();
    t.id = "TS";
    t.states = {State{{1, 0, 0}}, State{{2, 0, 0}}};
    return t;
}

inline Catalog testCatalog() {
    Catalog c;
    for (PieceType t : {makeS100(), makeC90(), makeLC(), makeSW(), makeTS()}) c[t.id] = t;
    return c;
}

}  // namespace train::testing
