#include "train/piece_type.hpp"

#include <cmath>
#include <iterator>
#include <numbers>

namespace train {

Segment Segment::line(Vec2 from, Vec2 to) {
    Segment g;
    g.kind = Kind::Line;
    g.from = from;
    g.to = to;
    return g;
}

Segment Segment::arc(Vec2 centre, double radius, double startAngle, double sweep) {
    Segment g;
    g.kind = Kind::Arc;
    g.centre = centre;
    g.radius = radius;
    g.startAngle = startAngle;
    g.sweep = sweep;
    return g;
}

double Segment::length() const {
    if (kind == Kind::Arc) return radius * std::abs(sweep);
    return std::hypot(to.x - from.x, to.y - from.y);
}

Vec2 Segment::pointAt(double t) const {
    if (kind == Kind::Arc) {
        double a = startAngle + t * sweep;
        return {centre.x + radius * std::cos(a), centre.y + radius * std::sin(a)};
    }
    return {from.x + t * (to.x - from.x), from.y + t * (to.y - from.y)};
}

double Segment::headingAt(double t) const {
    if (kind == Kind::Arc) {
        constexpr double kQuarter = std::numbers::pi / 2;
        return startAngle + t * sweep + (sweep < 0 ? -kQuarter : kQuarter);
    }
    return std::atan2(to.y - from.y, to.x - from.x);
}

Segment Segment::reversed() const {
    if (kind == Kind::Arc) return arc(centre, radius, startAngle + sweep, -sweep);
    return line(to, from);
}

double Path::length() const {
    double sum = 0;
    for (const Segment& g : segments) sum += g.length();
    return sum;
}

namespace {

// The segment at fraction t of the path's length, and the fraction along that segment.
std::pair<const Segment&, double> locate(const Path& path, double t) {
    double d = t * path.length();
    auto it = path.segments.begin();
    for (; std::next(it) != path.segments.end() && d > it->length(); ++it) d -= it->length();
    const double len = it->length();
    return {*it, len > 0 ? d / len : 0.0};
}

}  // namespace

Vec2 Path::pointAt(double t) const {
    const auto [segment, u] = locate(*this, t);
    return segment.pointAt(u);
}

double Path::headingAt(double t) const {
    const auto [segment, u] = locate(*this, t);
    return segment.headingAt(u);
}

Path Path::reversed() const {
    Path back{{}};
    for (auto it = segments.rbegin(); it != segments.rend(); ++it)
        back.segments.push_back(it->reversed());
    return back;
}

void PieceType::addPath(int entry, int exit, const Path& path) {
    paths[{entry, exit}] = path;
    paths[{exit, entry}] = path.reversed();
}

}  // namespace train
