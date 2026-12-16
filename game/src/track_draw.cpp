#include "track_draw.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "train/drive_box.hpp"

namespace {

using train::Layout;
using train::Path;
using train::Segment;
using train::Vec2;

constexpr float kBallastWidth = 40.0f;
constexpr float kSleeperAcross = 30.0f;
constexpr float kSleeperAlong = 3.0f;
constexpr double kSleeperPitch = 7.5;
constexpr float kRailOffset = 8.25f;
constexpr float kRailWidth = 1.0f;
constexpr float kJoinerAlong = 5.0f;
constexpr float kJoinerAcross = 1.6f;
constexpr float kBeamDepth = 6.0f;
constexpr float kBeamAcross = 32.0f;

constexpr ImU32 kBallast = IM_COL32(138, 128, 112, 255);
constexpr ImU32 kSleeper = IM_COL32(78, 56, 40, 255);
constexpr ImU32 kRail = IM_COL32(200, 200, 205, 255);
constexpr ImU32 kJoiner = IM_COL32(60, 60, 64, 255);

constexpr ImU32 kBeam = IM_COL32(35, 35, 38, 255);

constexpr ImU32 kDriveBoxColour = IM_COL32(170, 170, 172, 255);
constexpr ImU32 kKnobColour = IM_COL32(20, 20, 20, 255);

constexpr float kBodyLength = 190.0f;
constexpr float kBodyWidth = 36.0f;
constexpr float kOutline = 1.0f;
constexpr float kCabLength = 40.0f;
constexpr float kCabWidth = 30.0f;
constexpr float kCabOffset = 70.0f;  // ahead of the body centre
constexpr ImU32 kBodyColour = IM_COL32(150, 30, 30, 255);
constexpr ImU32 kOutlineColour = IM_COL32(20, 20, 20, 255);
constexpr ImU32 kCabColour = IM_COL32(200, 70, 60, 255);

// The draw target, with world points mapped to the screen.
struct Canvas {
    ImDrawList* dl;
    Vec2 centre;
    ImVec2 half;
    float minStroke;  // 1 px in points

    explicit Canvas(const DrawTarget& t)
        : dl(t.drawList),
          centre(t.viewCentre),
          half(t.displaySize.x * 0.5f, t.displaySize.y * 0.5f),
          minStroke(1.0f / t.pixelsPerPoint) {}

    ImVec2 toScreen(Vec2 p) const {
        return ImVec2(half.x + static_cast<float>(p.x - centre.x),
                      half.y - static_cast<float>(p.y - centre.y));
    }
    float stroke(float w) const { return std::max(w, minStroke); }
};

// Strokes every segment of the path, offset sideways by `offset` mm (left of travel positive).
void strokePath(const Canvas& v, const Path& path, float offset, float width, ImU32 col) {
    for (const Segment& g : path.segments) {
        if (g.kind == Segment::Kind::Arc) {
            double sgn = g.sweep < 0 ? -1 : 1;
            double r = g.radius - sgn * offset;
            ImVec2 c = v.toScreen(g.centre);
            // Screen y is flipped, so world angles are negated.
            v.dl->PathArcTo(c, static_cast<float>(r), static_cast<float>(-g.startAngle),
                            static_cast<float>(-(g.startAngle + g.sweep)), 0);
            v.dl->PathStroke(col, ImDrawFlags_None, v.stroke(width));
        } else {
            double length = g.length();
            Vec2 n{-(g.to.y - g.from.y) / length, (g.to.x - g.from.x) / length};
            Vec2 a{g.from.x + n.x * offset, g.from.y + n.y * offset};
            Vec2 b{g.to.x + n.x * offset, g.to.y + n.y * offset};
            v.dl->AddLine(v.toScreen(a), v.toScreen(b), col, v.stroke(width));
        }
    }
}

// Filled rectangle centred at `c`, `along` mm long in direction `dir`, `across` mm wide.
void fillRect(const Canvas& v, Vec2 c, Vec2 dir, float along, float across, ImU32 col) {
    Vec2 n{-dir.y, dir.x};
    double a = along * 0.5, b = across * 0.5;
    auto corner = [&](double sa, double sb) {
        return v.toScreen({c.x + dir.x * a * sa + n.x * b * sb, c.y + dir.y * a * sa + n.y * b * sb});
    };
    v.dl->AddQuadFilled(corner(-1, -1), corner(1, -1), corner(1, 1), corner(-1, 1), col);
}

// The track of a piece with no path, in its local frame: from joint A into the piece.
Path stubOf(const train::PieceType& type) {
    const train::Joint& a = type.joints.front();
    return Path::line(a.pos, {a.pos.x - type.stubLength * std::cos(a.angle),
                              a.pos.y - type.stubLength * std::sin(a.angle)});
}

// The track of each placed piece in world coordinates: its paths, each once, from its lower joint
// (on a switch, the root), or its stub.
template <typename F>
void forEachPieceWithPaths(const Layout& layout, F&& f) {
    const auto& pieces = layout.pieces();
    std::vector<Path> paths;
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        paths.clear();
        const train::PieceType& type = layout.typeOf(i);
        if (type.stubLength > 0) paths.push_back(train::toWorld(pieces[i], stubOf(type)));
        for (const auto& [key, path] : type.paths) {
            if (key.first < key.second) paths.push_back(train::toWorld(pieces[i], path));
        }
        if (!paths.empty()) f(type, paths);
    }
}

template <typename F>
void forEachPath(const Layout& layout, F&& f) {
    forEachPieceWithPaths(layout, [&](const train::PieceType&, const std::vector<Path>& paths) {
        for (const Path& path : paths) f(path);
    });
}

}  // namespace

void drawTrack(const DrawTarget& target, const Layout& layout) {
    const Canvas v(target);

    forEachPath(layout, [&](const Path& path) { strokePath(v, path, 0, kBallastWidth, kBallast); });

    // Sleepers are spaced from the start of each path, at one pitch per piece: a switch's routes
    // share their root, so there their sleepers coincide and look like one track.
    forEachPieceWithPaths(layout, [&](const train::PieceType&, const std::vector<Path>& paths) {
        double shortest = paths.front().length();
        for (const Path& path : paths) shortest = std::min(shortest, path.length());
        const double pitch = shortest / std::max(1.0, std::floor(shortest / kSleeperPitch));
        for (const Path& path : paths) {
            const double length = path.length();
            for (int i = 0; (i + 0.5) * pitch < length; ++i) {
                double t = (i + 0.5) * pitch / length;
                double h = path.headingAt(t);
                fillRect(v, path.pointAt(t), {std::cos(h), std::sin(h)}, kSleeperAlong,
                         kSleeperAcross, kSleeper);
            }
        }
    });

    forEachPath(layout, [&](const Path& path) {
        strokePath(v, path, kRailOffset, kRailWidth, kRail);
        strokePath(v, path, -kRailOffset, kRailWidth, kRail);
    });

    // The bumper beam of a buffer stop, just beyond the end of its stub.
    forEachPieceWithPaths(layout, [&](const train::PieceType& type, const std::vector<Path>& paths) {
        if (type.stubLength <= 0) return;
        const Path& stub = paths.front();
        const double h = stub.headingAt(1);
        const Vec2 dir{std::cos(h), std::sin(h)}, end = stub.pointAt(1);
        fillRect(v, {end.x + dir.x * kBeamDepth / 2, end.y + dir.y * kBeamDepth / 2}, dir,
                 kBeamDepth, kBeamAcross, kBeam);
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

void drawDriveBoxes(const DrawTarget& target, const Layout& layout) {
    const Canvas v(target);
    for (int i = 0; i < static_cast<int>(layout.pieces().size()); ++i) {
        const int boxes = static_cast<int>(layout.typeOf(i).driveBoxes.size());
        for (int b = 0; b < boxes; ++b) {
            const auto box = train::driveBoxPose(layout, {i, b});
            const Vec2 dir{std::cos(box->angle), std::sin(box->angle)};
            fillRect(v, box->centre, dir, train::kDriveBoxLength, train::kDriveBoxWidth,
                     kDriveBoxColour);
            fillRect(v, *train::driveKnob(layout, {i, b}), dir, train::kDriveKnobSize,
                     train::kDriveKnobSize, kKnobColour);
        }
    }
}

void drawLocomotive(const DrawTarget& target, const Layout& layout, const train::Locomotive& loco,
                    double bogieSpacing) {
    auto rear = train::rearBogie(layout, loco.front, bogieSpacing);
    if (rear) {
        const Canvas v(target);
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
