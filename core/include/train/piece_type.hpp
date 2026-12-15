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

struct Joint {
    Vec2 pos;
    double angle;  // outward direction, radians
};

struct Path {
    enum class Kind { Line, Arc };
    Kind kind = Kind::Line;
    Vec2 from, to;                // Line
    Vec2 centre;                  // Arc
    double radius = 0;
    double startAngle = 0;
    double sweep = 0;             // signed, CCW positive

    static Path line(Vec2 from, Vec2 to);
    static Path arc(Vec2 centre, double radius, double startAngle, double sweep);

    double length() const;
    Vec2 pointAt(double t) const;  // t in [0, 1], proportional to distance
    Path reversed() const;
};

struct State {
    std::vector<int> route;  // per entry joint: exit joint, or kDeadEnd
};

struct PieceType {
    std::string id;
    std::vector<Joint> joints;
    std::map<std::pair<int, int>, Path> paths;  // (entry, exit); reverses are always present
    std::vector<State> states;

    // Adds the path and its reverse.
    void addPath(int entry, int exit, const Path& path);
};

using Catalog = std::map<std::string, PieceType>;

}  // namespace train
