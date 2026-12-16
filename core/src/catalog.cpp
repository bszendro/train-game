#include "train/catalog.hpp"

#include <cmath>
#include <numbers>

namespace train {

namespace {

constexpr double kPi = std::numbers::pi;

PieceType straight(const char* id, double length) {
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}, {{length, 0}, 0}};
    t.addPath(0, 1, Path::line({0, 0}, {length, 0}));
    t.states = {State{{1, 0}}};
    return t;
}

PieceType curve(const char* id, double radius, double degrees) {
    double sweep = degrees * kPi / 180.0;
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi},
                {{radius * std::sin(sweep), radius * (1 - std::cos(sweep))}, sweep}};
    t.addPath(0, 1, Path::arc({0, radius}, radius, -kPi / 2, sweep));
    t.states = {State{{1, 0}}};
    return t;
}

// A curved switch: A is the root; B the inner branch, an arc like the curve of the same radius and
// angle; C the outer branch, a `lead` mm straight before the same arc. `turn` is +1 for a left
// switch, -1 for its mirror image. State 0 routes A -> B, state 1 A -> C; B and C always lead to A.
PieceType curvedSwitch(const char* id, double radius, double degrees, double lead, double turn) {
    double sweep = degrees * kPi / 180.0;
    Vec2 b{radius * std::sin(sweep), turn * radius * (1 - std::cos(sweep))};
    Vec2 centre{0, turn * radius};
    Segment arc = Segment::arc(centre, radius, -turn * kPi / 2, turn * sweep);
    Segment outerArc = arc;
    outerArc.centre.x += lead;
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}, {b, turn * sweep}, {{b.x + lead, b.y}, turn * sweep}};
    t.addPath(0, 1, Path{{arc}});
    t.addPath(0, 2, Path{{Segment::line({0, 0}, {lead, 0}), outerArc}});
    t.states = {State{{1, 0, 0}}, State{{2, 0, 0}}};
    // The drive box: on the convex side, 37 mm from the A -> B centreline, 60 mm along from A,
    // which keeps it clear of both routes' ballast.
    const double along = 60 / radius, out = radius + 37;
    t.driveBox = DriveBox{{out * std::sin(along), turn * (radius - out * std::cos(along))},
                          turn * along, turn};
    return t;
}

// A dead end: one joint and no path, so it can't be entered. Only its look has a length.
PieceType bufferStop(const char* id, double stubLength) {
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}};
    t.states = {State{{kDeadEnd}}};
    t.stubLength = stubLength;
    return t;
}

}  // namespace

Catalog fleischmannCatalog() {
    Catalog c;
    for (PieceType t : {straight("6101", 200), straight("6102", 105), straight("6103", 100),
                        curve("6120", 356.5, 36), curve("6122", 356.5, 18),
                        curve("6125", 420, 36), curve("6127", 420, 18),
                        curvedSwitch("6174", 356.5, 36, 63.5, 1),
                        curvedSwitch("6175", 356.5, 36, 63.5, -1),
                        bufferStop("6116", 50)})
        c[t.id] = t;
    return c;
}

}  // namespace train
