#include "train/piece_type.hpp"

#include <cmath>

namespace train {

Path Path::line(Vec2 from, Vec2 to) {
    Path p;
    p.kind = Kind::Line;
    p.from = from;
    p.to = to;
    return p;
}

Path Path::arc(Vec2 centre, double radius, double startAngle, double sweep) {
    Path p;
    p.kind = Kind::Arc;
    p.centre = centre;
    p.radius = radius;
    p.startAngle = startAngle;
    p.sweep = sweep;
    return p;
}

double Path::length() const {
    if (kind == Kind::Arc) return radius * std::abs(sweep);
    return std::hypot(to.x - from.x, to.y - from.y);
}

Vec2 Path::pointAt(double t) const {
    if (kind == Kind::Arc) {
        double a = startAngle + t * sweep;
        return {centre.x + radius * std::cos(a), centre.y + radius * std::sin(a)};
    }
    return {from.x + t * (to.x - from.x), from.y + t * (to.y - from.y)};
}

Path Path::reversed() const {
    if (kind == Kind::Arc) return arc(centre, radius, startAngle + sweep, -sweep);
    return line(to, from);
}

void PieceType::addPath(int entry, int exit, const Path& path) {
    paths[{entry, exit}] = path;
    paths[{exit, entry}] = path.reversed();
}

}  // namespace train
