#include "train/locomotive.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace train {

namespace {

const Path* findPath(const Layout& layout, int piece, int entry, int exit) {
    if (piece < 0 || piece >= static_cast<int>(layout.pieces().size())) return nullptr;
    const auto& paths = layout.typeOf(piece).paths;
    auto it = paths.find({entry, exit});
    return it == paths.end() ? nullptr : &it->second;
}

Vec2 toWorld(const PlacedPiece& p, Vec2 v) {
    double c = std::cos(p.angle), s = std::sin(p.angle);
    return {p.pos.x + c * v.x - s * v.y, p.pos.y + s * v.x + c * v.y};
}

}  // namespace

int routeOf(const Layout& layout, int piece, int joint) {
    const PlacedPiece& p = layout.pieces()[piece];
    const auto& route = layout.typeOf(piece).states.at(p.state).route;
    if (joint < 0 || joint >= static_cast<int>(route.size())) return kDeadEnd;
    return route[joint];
}

std::optional<double> pathLength(const Layout& layout, int piece, int entry, int exit) {
    const Path* p = findPath(layout, piece, entry, exit);
    if (!p) return std::nullopt;
    return p->length();
}

std::optional<BogiePos> enterAt(const Layout& layout, int piece, int entry, double s) {
    if (piece < 0 || piece >= static_cast<int>(layout.pieces().size())) return std::nullopt;
    int exit = routeOf(layout, piece, entry);
    if (exit == kDeadEnd) return std::nullopt;
    auto len = pathLength(layout, piece, entry, exit);
    if (!len || s < 0 || s > *len) return std::nullopt;
    return BogiePos{piece, entry, exit, s};
}

Pose poseAt(const Layout& layout, const BogiePos& pos) {
    const Path& path = *findPath(layout, pos.piece, pos.entry, pos.exit);
    const PlacedPiece& piece = layout.pieces()[pos.piece];
    double len = path.length();
    double t = len > 0 ? std::clamp(pos.s / len, 0.0, 1.0) : 0.0;
    double local;
    if (path.kind == Path::Kind::Arc) {
        double a = path.startAngle + t * path.sweep;
        local = a + (path.sweep < 0 ? -std::numbers::pi / 2 : std::numbers::pi / 2);
    } else {
        local = std::atan2(path.to.y - path.from.y, path.to.x - path.from.x);
    }
    return {toWorld(piece, path.pointAt(t)), local + piece.angle};
}

std::optional<BogiePos> walk(const Layout& layout, BogiePos pos, double distance) {
    auto len = pathLength(layout, pos.piece, pos.entry, pos.exit);
    if (!len) return std::nullopt;
    pos.s += distance;
    // A closed loop of zero-length paths would never use up the distance: after more
    // zero-length hops in a row than there are pieces, treat it as off the track.
    int emptyHops = 0;
    while (pos.s > *len || pos.s < 0) {
        const bool forward = pos.s > *len;
        const double remainder = forward ? pos.s - *len : -pos.s;
        const int leaving = forward ? pos.exit : pos.entry;
        const auto& link = layout.pieces()[pos.piece].connections[leaving];
        if (!link) return std::nullopt;  // an unconnected joint
        const int j = link->joint;
        const int x = routeOf(layout, link->piece, j);
        if (x == kDeadEnd) return std::nullopt;  // can't enter here
        if (forward) {
            pos = {link->piece, j, x, remainder};
        } else {
            pos = {link->piece, x, j, 0};  // s set below from the (X, J) path length
        }
        len = pathLength(layout, pos.piece, pos.entry, pos.exit);
        if (!len) return std::nullopt;
        if (!forward) pos.s = *len - remainder;
        emptyHops = *len > 0 ? 0 : emptyHops + 1;
        if (emptyHops > static_cast<int>(layout.pieces().size())) return std::nullopt;
    }
    return pos;
}

std::optional<BogiePos> rearBogie(const Layout& layout, const BogiePos& front, double spacing) {
    return walk(layout, front, -spacing);
}

Pose bodyPose(Vec2 rear, Vec2 front) {
    return {{(rear.x + front.x) / 2, (rear.y + front.y) / 2},
            std::atan2(front.y - rear.y, front.x - rear.x)};
}

void step(const Layout& layout, Locomotive& loco, double dt, double spacing) {
    dt = std::clamp(dt, 0.0, kMaxDt);
    auto front = walk(layout, loco.front, loco.speed * dt);
    if (front && rearBogie(layout, *front, spacing)) {
        loco.front = *front;
    } else {
        loco.speed = 0;
    }
}

std::string describe(const Layout& layout, const Locomotive& loco, double spacing) {
    const BogiePos& f = loco.front;
    std::string out;
    auto line = [&out](const char* key, const std::string& value) {
        out += key;
        out += '=';
        out += value;
        out += '\n';
    };
    auto number = [&line](const char* key, double v) {
        char b[64];
        std::snprintf(b, sizeof b, "%.3f", v);
        line(key, b);
    };
    const PlacedPiece& piece = layout.pieces()[f.piece];
    Pose pose = poseAt(layout, f);
    line("loco_piece", std::to_string(f.piece));
    if (!piece.id.empty()) line("loco_piece_id", piece.id);
    line("loco_entry", std::string(1, static_cast<char>('A' + f.entry)));
    line("loco_exit", std::string(1, static_cast<char>('A' + f.exit)));
    number("loco_s", f.s);
    number("loco_x", pose.pos.x);
    number("loco_y", pose.pos.y);
    number("loco_heading_deg", pose.heading * 180.0 / std::numbers::pi);
    number("loco_speed", loco.speed);
    if (auto rear = rearBogie(layout, f, spacing)) {
        Pose rp = poseAt(layout, *rear);
        number("rear_x", rp.pos.x);
        number("rear_y", rp.pos.y);
    }
    return out;
}

}  // namespace train
