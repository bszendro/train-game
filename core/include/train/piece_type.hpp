#pragma once
// Piece types: joints (stored, not derived), paths keyed (entry, exit), per-state routes.
// World units mm, y up, angles in radians CCW. Piece-local frame: joint A at the origin.
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "train/geometry.hpp"

namespace train {

// "Can't enter here": the route of an entry joint in a state that doesn't allow entering.
inline constexpr int kDeadEnd = -1;

// Joint A: on a switch, the root.
inline constexpr int kRootJoint = 0;

struct Joint {
    Vec2 pos;
    double angle;  // outward direction, radians
};

// One line or arc of a path.
struct Segment {
    enum class Kind { Line, Arc };
    Kind kind = Kind::Line;
    Vec2 from, to;                // Line
    Vec2 centre;                  // Arc
    double radius = 0;
    double startAngle = 0;
    double sweep = 0;             // signed, CCW positive

    static Segment line(Vec2 from, Vec2 to);
    static Segment arc(Vec2 centre, double radius, double startAngle, double sweep);

    double length() const;
    Vec2 pointAt(double t) const;    // t in [0, 1], proportional to distance
    double headingAt(double t) const;  // direction of travel, radians
    Segment reversed() const;
};

// Segments joined end to end; there is always at least one.
struct Path {
    std::vector<Segment> segments{Segment{}};

    static Path line(Vec2 from, Vec2 to) { return {{Segment::line(from, to)}}; }
    static Path arc(Vec2 centre, double radius, double startAngle, double sweep) {
        return {{Segment::arc(centre, radius, startAngle, sweep)}};
    }

    double length() const;
    Vec2 pointAt(double t) const;  // t in [0, 1], proportional to distance over all segments
    double headingAt(double t) const;
    Path reversed() const;
};

struct State {
    std::vector<int> route;  // per entry joint: exit joint, or kDeadEnd
    // What the dump calls this state, on a switch whose states aren't named by a branch from the
    // root. Empty = the branch's joint letter.
    std::string name{};
};

// A switch's drive box in the piece's local frame: its centre, the direction of its
// long side, which side of that direction the track is on (+1 left, -1 right) and how far from
// the centre the track's centreline is, which is what mirroring the box across the track takes.
// A click on it throws the switch to the state it selects, or back to 0 if that state is set.
struct DriveBox {
    Vec2 centre;
    double angle = 0;  // radians
    double trackSide = 1;
    double trackDistance = 0;  // mm
    int selects = 1;           // a state other than 0
};

// A trimmed end: the body of the route `path` (entry < exit) is clipped where it enters the strip
// ahead of `joint`, as wide as the body and as long as the piece attached there needs, so a plain
// piece fits against the joint. As with drive boxes, which systems use it is up to the catalogue.
// A piece's body (its ballast bed) is this wide, the same for every piece of both track systems.
inline constexpr double kTrackBodyWidth = 32.8;  // mm

inline constexpr double kTrimStripLength = 80.0;  // mm, outward from the joint

struct Trim {
    int joint;
    std::pair<int, int> path;
};

struct PieceType {
    std::string id;
    std::vector<Joint> joints;
    std::map<std::pair<int, int>, Path> paths;  // (entry, exit); reverses are always present
    std::vector<State> states;
    std::vector<DriveBox> driveBoxes;  // switches only
    std::vector<Trim> trims;           // ends whose route bodies are clipped; usually none
    // Look of a piece with no path (a buffer stop): mm of track drawn from joint A into the
    // piece, ending in a bumper beam. 0 = none.
    double stubLength = 0;

    // Adds the path and its reverse.
    void addPath(int entry, int exit, const Path& path);
};

// The joint the root leads to in `state`: on a switch, the state's branch.
inline int branchOf(const PieceType& type, int state) {
    return type.states.at(state).route.at(kRootJoint);
}

using Catalog = std::map<std::string, PieceType>;

}  // namespace train
