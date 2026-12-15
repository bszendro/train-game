#include "track_draw.hpp"

#include <algorithm>
#include <cmath>

namespace {

using train::Layout;
using train::Path;
using train::Vec2;

constexpr float kBallastWidth = 40.0f;
constexpr float kSleeperAcross = 30.0f;
constexpr float kSleeperAlong = 3.0f;
constexpr double kSleeperPitch = 7.5;
constexpr float kRailOffset = 8.25f;
constexpr float kRailWidth = 1.0f;
constexpr float kJoinerAlong = 5.0f;
constexpr float kJoinerAcross = 1.6f;

constexpr ImU32 kBallast = IM_COL32(138, 128, 112, 255);
constexpr ImU32 kSleeper = IM_COL32(78, 56, 40, 255);
constexpr ImU32 kRail = IM_COL32(200, 200, 205, 255);
constexpr ImU32 kJoiner = IM_COL32(60, 60, 64, 255);

constexpr float kBodyLength = 190.0f;
constexpr float kBodyWidth = 36.0f;
constexpr float kOutline = 1.0f;
constexpr float kCabLength = 40.0f;
constexpr float kCabWidth = 30.0f;
constexpr float kCabOffset = 70.0f;  // ahead of the body centre
constexpr ImU32 kBodyColour = IM_COL32(150, 30, 30, 255);
constexpr ImU32 kOutlineColour = IM_COL32(20, 20, 20, 255);
constexpr ImU32 kCabColour = IM_COL32(200, 70, 60, 255);

struct View {
    ImDrawList* dl;
    Vec2 centre;
    ImVec2 half;
    float minStroke;  // 1 px in points

    ImVec2 toScreen(Vec2 p) const {
        return ImVec2(half.x + static_cast<float>(p.x - centre.x),
                      half.y - static_cast<float>(p.y - centre.y));
    }
    float stroke(float w) const { return std::max(w, minStroke); }
};

// A path in world coordinates.
struct WorldPath {
    Path::Kind kind;
    Vec2 from, to;  // line
    Vec2 centre;    // arc
    double radius, startAngle, sweep;
    double length;
    Vec2 point(double t) const {
        if (kind == Path::Kind::Arc) {
            double a = startAngle + t * sweep;
            return {centre.x + radius * std::cos(a), centre.y + radius * std::sin(a)};
        }
        return {from.x + t * (to.x - from.x), from.y + t * (to.y - from.y)};
    }
    // Unit tangent in the direction of travel.
    Vec2 tangent(double t) const {
        if (kind == Path::Kind::Arc) {
            double a = startAngle + t * sweep;
            double sgn = sweep < 0 ? -1 : 1;
            return {-sgn * std::sin(a), sgn * std::cos(a)};
        }
        return {(to.x - from.x) / length, (to.y - from.y) / length};
    }
};

Vec2 transform(const train::PlacedPiece& p, Vec2 v) {
    double c = std::cos(p.angle), s = std::sin(p.angle);
    return {p.pos.x + c * v.x - s * v.y, p.pos.y + s * v.x + c * v.y};
}

WorldPath toWorld(const train::PlacedPiece& piece, const Path& p) {
    WorldPath w{};
    w.kind = p.kind;
    w.length = p.length();
    if (p.kind == Path::Kind::Arc) {
        w.centre = transform(piece, p.centre);
        w.radius = p.radius;
        w.startAngle = p.startAngle + piece.angle;
        w.sweep = p.sweep;
    } else {
        w.from = transform(piece, p.from);
        w.to = transform(piece, p.to);
    }
    return w;
}

// Strokes the path offset sideways by `offset` mm (left of travel positive).
void strokePath(const View& v, const WorldPath& w, float offset, float width, ImU32 col) {
    if (w.kind == Path::Kind::Arc) {
        double sgn = w.sweep < 0 ? -1 : 1;
        double r = w.radius - sgn * offset;
        ImVec2 c = v.toScreen(w.centre);
        // Screen y is flipped, so world angles are negated.
        v.dl->PathArcTo(c, static_cast<float>(r), static_cast<float>(-w.startAngle),
                        static_cast<float>(-(w.startAngle + w.sweep)), 0);
        v.dl->PathStroke(col, ImDrawFlags_None, v.stroke(width));
    } else {
        Vec2 n{-(w.to.y - w.from.y) / w.length, (w.to.x - w.from.x) / w.length};
        Vec2 a{w.from.x + n.x * offset, w.from.y + n.y * offset};
        Vec2 b{w.to.x + n.x * offset, w.to.y + n.y * offset};
        v.dl->AddLine(v.toScreen(a), v.toScreen(b), col, v.stroke(width));
    }
}

// Filled rectangle centred at `c`, `along` mm long in direction `dir`, `across` mm wide.
void fillRect(const View& v, Vec2 c, Vec2 dir, float along, float across, ImU32 col) {
    Vec2 n{-dir.y, dir.x};
    double a = along * 0.5, b = across * 0.5;
    auto corner = [&](double sa, double sb) {
        return v.toScreen({c.x + dir.x * a * sa + n.x * b * sb, c.y + dir.y * a * sa + n.y * b * sb});
    };
    v.dl->AddQuadFilled(corner(-1, -1), corner(1, -1), corner(1, 1), corner(-1, 1), col);
}

View makeView(ImDrawList* dl, Vec2 mapSize, ImVec2 displaySize, float pixelsPerPoint) {
    return {dl, {mapSize.x * 0.5, mapSize.y * 0.5}, {displaySize.x * 0.5f, displaySize.y * 0.5f},
            1.0f / pixelsPerPoint};
}

template <typename F>
void forEachPath(const Layout& layout, F&& f) {
    const auto& pieces = layout.pieces();
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        for (const auto& [key, path] : layout.typeOf(i).paths) {
            if (key.first < key.second) f(toWorld(pieces[i], path));  // each path once
        }
    }
}

}  // namespace

void drawTrack(ImDrawList* dl, const Layout& layout, Vec2 mapSize, ImVec2 displaySize,
               float pixelsPerPoint) {
    View v = makeView(dl, mapSize, displaySize, pixelsPerPoint);

    forEachPath(layout, [&](const WorldPath& w) { strokePath(v, w, 0, kBallastWidth, kBallast); });

    forEachPath(layout, [&](const WorldPath& w) {
        int n = std::max(1, static_cast<int>(std::floor(w.length / kSleeperPitch)));
        for (int i = 0; i < n; ++i) {
            double t = (i + 0.5) / n;
            fillRect(v, w.point(t), w.tangent(t), kSleeperAlong, kSleeperAcross, kSleeper);
        }
    });

    forEachPath(layout, [&](const WorldPath& w) {
        strokePath(v, w, kRailOffset, kRailWidth, kRail);
        strokePath(v, w, -kRailOffset, kRailWidth, kRail);
    });

    // One rail joiner per rail for each connected joint pair, drawn once.
    const auto& pieces = layout.pieces();
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        for (int j = 0; j < static_cast<int>(pieces[i].connections.size()); ++j) {
            const auto& other = pieces[i].connections[j];
            if (!other || std::make_pair(other->piece, other->joint) < std::make_pair(i, j)) continue;
            train::JointPose jp = layout.jointPose({i, j});
            Vec2 dir{std::cos(jp.angle), std::sin(jp.angle)};
            Vec2 n{-dir.y, dir.x};
            for (double side : {-1.0, 1.0}) {
                Vec2 c{jp.pos.x + n.x * kRailOffset * side, jp.pos.y + n.y * kRailOffset * side};
                fillRect(v, c, dir, kJoinerAlong, kJoinerAcross, kJoiner);
            }
        }
    }
}

void drawLocomotive(ImDrawList* dl, const Layout& layout, Vec2 mapSize, ImVec2 displaySize,
                    float pixelsPerPoint, const train::Locomotive& loco, double bogieSpacing) {
    auto rear = train::rearBogie(layout, loco.front, bogieSpacing);
    if (rear) {
        View v = makeView(dl, mapSize, displaySize, pixelsPerPoint);
        train::Pose body = train::bodyPose(train::poseAt(layout, *rear).pos,
                                           train::poseAt(layout, loco.front).pos);
        Vec2 dir{std::cos(body.heading), std::sin(body.heading)};
        // The 1 mm outline is centred on the 190 x 36 mm body's edge, as in the prototype.
        fillRect(v, body.pos, dir, kBodyLength + kOutline, kBodyWidth + kOutline, kOutlineColour);
        fillRect(v, body.pos, dir, kBodyLength - kOutline, kBodyWidth - kOutline, kBodyColour);
        Vec2 cab{body.pos.x + dir.x * kCabOffset, body.pos.y + dir.y * kCabOffset};
        fillRect(v, cab, dir, kCabLength, kCabWidth, kCabColour);
    }
}
