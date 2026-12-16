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
    t.driveBoxes = {DriveBox{{out * std::sin(along), turn * (radius - out * std::cos(along))},
                             turn * along, turn, 37}};
    return t;
}

// A standard point: A is the root; B the straight branch, `length` mm ahead; C the curved branch,
// the same arc as the curve of that radius and angle. `turn` is +1 for a left point, -1 for its
// mirror image. State 0 routes A -> B, state 1 A -> C; B and C always lead to A.
PieceType standardPoint(const char* id, double length, double radius, double degrees, double turn) {
    double sweep = degrees * kPi / 180.0;
    Vec2 c{radius * std::sin(sweep), turn * radius * (1 - std::cos(sweep))};
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}, {{length, 0}, 0}, {c, turn * sweep}};
    t.addPath(0, 1, Path::line({0, 0}, {length, 0}));
    t.addPath(0, 2, Path::arc({0, turn * radius}, radius, -turn * kPi / 2, turn * sweep));
    t.states = {State{{1, 0, 0}}, State{{2, 0, 0}}};
    // The drive box: beside the root half, 37 mm from the straight on the side away from the
    // branch.
    t.driveBoxes = {DriveBox{{60, -turn * 37}, 0, turn, 37}};
    return t;
}

// A three-way point: the left standard point with its mirror image's branch added as joint D.
// State 0 routes A -> B, 1 A -> C (left), 2 A -> D (right). One drive box per side, mirror images,
// each selecting the branch on its side.
PieceType threeWayPoint(const char* id, double length, double radius, double degrees) {
    PieceType t = standardPoint(id, length, radius, degrees, 1);
    const PieceType right = standardPoint(id, length, radius, degrees, -1);
    t.joints.push_back(right.joints[2]);
    t.addPath(0, 3, right.paths.at({0, 2}));
    t.states = {State{{1, 0, 0, 0}}, State{{2, 0, 0, 0}}, State{{3, 0, 0, 0}}};
    t.driveBoxes = {DriveBox{{60, 37}, 0, -1, 37, 1}, DriveBox{{60, -37}, 0, 1, 37, 2}};
    return t;
}

// A path turned half a turn about `centre`.
Path reflected(Path path, Vec2 centre) {
    auto flip = [centre](Vec2 p) { return Vec2{2 * centre.x - p.x, 2 * centre.y - p.y}; };
    for (Segment& g : path.segments) {
        if (g.kind == Segment::Kind::Arc) {
            g.centre = flip(g.centre);
            g.startAngle += kPi;
        } else {
            g.from = flip(g.from);
            g.to = flip(g.to);
        }
    }
    return path;
}

// A left double slip: a straight A -> B of `length` mm, crossed at its middle by a straight
// C -> D of `diagonal` mm at `degrees`, and a slip path at each acute corner. A -> D is an arc
// tangent to the straight at A followed by a straight along the diagonal into D; C -> B is that
// turned half a turn about the centre. State 0 is the crossing (A <-> B, C <-> D), state 1 the
// branch-off (A <-> D, C <-> B). It has no root. One drive box, at the middle on D's side.
PieceType doubleSlip(const char* id, double length, double diagonal, double degrees) {
    const double sweep = degrees * kPi / 180.0;
    const Vec2 along{std::cos(sweep), std::sin(sweep)};
    const Vec2 centre{length / 2, 0};
    const Vec2 c{centre.x - diagonal / 2 * along.x, -diagonal / 2 * along.y};
    const Vec2 d{centre.x + diagonal / 2 * along.x, diagonal / 2 * along.y};
    // The arc and the straight close on D: R sin + l cos = Dx and R (1 - cos) + l sin = Dy.
    const double radius = (d.x * along.y - d.y * along.x) / (1 - along.x);
    const Vec2 arcEnd{radius * along.y, radius * (1 - along.x)};
    const Path slip{{Segment::arc({0, radius}, radius, -kPi / 2, sweep), Segment::line(arcEnd, d)}};
    PieceType t;
    t.id = id;
    t.joints = {{{0, 0}, kPi}, {{length, 0}, 0}, {c, kPi + sweep}, {d, sweep}};
    t.addPath(0, 1, Path::line({0, 0}, {length, 0}));
    t.addPath(2, 3, Path::line(c, d));
    t.addPath(0, 3, slip);
    t.addPath(1, 2, reflected(slip, centre));
    t.states = {State{{1, 0, 3, 2}}, State{{3, 2, 1, 0}}};
    t.stateNames = {"crossing", "branch"};
    // 40 mm from the straight: at 37 the box would touch the A -> D route's ballast.
    t.driveBoxes = {DriveBox{{centre.x, 40}, 0, -1, 40}};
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
                        straight("6114", 100), curve("6138", 647, 18),
                        curve("6120", 356.5, 36), curve("6122", 356.5, 18),
                        curve("6125", 420, 36), curve("6127", 420, 18),
                        curvedSwitch("6174", 356.5, 36, 63.5, 1),
                        curvedSwitch("6175", 356.5, 36, 63.5, -1),
                        standardPoint("6170", 200, 647, 18, 1),
                        standardPoint("6171", 200, 647, 18, -1),
                        threeWayPoint("6157", 200, 647, 18),
                        doubleSlip("6164", 200, 210, 18),
                        bufferStop("6116", 50)})
        c[t.id] = t;
    return c;
}

}  // namespace train
