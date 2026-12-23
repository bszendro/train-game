#include "track_draw.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "train/drive_box.hpp"

namespace {

using train::JointPose;
using train::Layout;
using train::Path;
using train::Segment;
using train::Vec2;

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

// The calibration overlay over image-drawn pieces: thin lines, 1 px wide.
constexpr ImU32 kOverlayRail = IM_COL32(0, 230, 255, 255);
constexpr ImU32 kOverlayBody = IM_COL32(255, 230, 0, 255);
constexpr ImU32 kOverlayJoint = IM_COL32(255, 40, 200, 255);
// A joint tick reaches kJointTickMargin past the Body on each side, so its ends show beyond the
// image's ballast (38.4 mm wide for G250) as well as the Body outline.
constexpr double kJointTickMargin = 5.6;  // mm
// mm, centred on the joint: 44 mm.
constexpr double kJointTickAcross = train::kTrackBodyWidth + 2 * kJointTickMargin;
constexpr double kJointTickOut = 4.0;      // mm, the short stem pointing out of the joint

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

using Poly = std::vector<Vec2>;

// The draw target, with world points mapped to the screen.
struct Canvas {
    ImDrawList* dl;
    Vec2 centre;
    ImVec2 half;
    float pointsPerMm;
    float minStroke;  // 1 px in mm

    explicit Canvas(const DrawTarget& t)
        : dl(t.drawList),
          centre(t.viewCentre),
          half(t.displaySize.x * 0.5f, t.displaySize.y * 0.5f),
          pointsPerMm(static_cast<float>(t.pointsPerMm)),
          minStroke(1.0f / (t.pixelsPerPoint * pointsPerMm)) {}

    ImVec2 toScreen(Vec2 p) const {
        return ImVec2(half.x + static_cast<float>(p.x - centre.x) * pointsPerMm,
                      half.y - static_cast<float>(p.y - centre.y) * pointsPerMm);
    }
    // A world length (mm) in points.
    float toPoints(double mm) const { return static_cast<float>(mm) * pointsPerMm; }
    // A stroke width of `w` mm, at least 1 px, in points.
    float stroke(float w) const { return toPoints(std::max(w, minStroke)); }
};

// Strokes every segment of the path, offset sideways by `offset` mm (left of travel positive).
void strokePath(const Canvas& v, const Path& path, float offset, float width, ImU32 col) {
    for (const Segment& g : path.segments) {
        if (g.kind == Segment::Kind::Arc) {
            double sgn = g.sweep < 0 ? -1 : 1;
            double r = g.radius - sgn * offset;
            ImVec2 c = v.toScreen(g.centre);
            // Screen y is flipped, so world angles are negated.
            v.dl->PathArcTo(c, v.toPoints(r), static_cast<float>(-g.startAngle),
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

// The corners of the rectangle centred at `c`, `along` mm long in direction `dir`, `across` wide.
Poly rectCorners(Vec2 c, Vec2 dir, float along, float across) {
    Vec2 n{-dir.y, dir.x};
    double a = along * 0.5, b = across * 0.5;
    auto corner = [&](double sa, double sb) {
        return Vec2{c.x + dir.x * a * sa + n.x * b * sb, c.y + dir.y * a * sa + n.y * b * sb};
    };
    return {corner(-1, -1), corner(1, -1), corner(1, 1), corner(-1, 1)};
}

// Filled rectangle centred at `c`, `along` mm long in direction `dir`, `across` mm wide.
void fillRect(const Canvas& v, Vec2 c, Vec2 dir, float along, float across, ImU32 col) {
    const Poly r = rectCorners(c, dir, along, across);
    v.dl->AddQuadFilled(v.toScreen(r[0]), v.toScreen(r[1]), v.toScreen(r[2]), v.toScreen(r[3]), col);
}


// A track path of a placed piece, with the strips where its body is clipped (the piece type's
// trims for this route, in world coordinates).
struct TrackPath {
    Path path;
    std::vector<JointPose> strips;
};

// The part of `poly` (convex) on the side of the line through `pt` that `normal` points to, or
// the other side when `keep` is false.
Poly clipHalf(const Poly& poly, Vec2 pt, Vec2 normal, bool keep) {
    const double sgn = keep ? 1 : -1;
    auto dist = [&](Vec2 p) { return sgn * ((p.x - pt.x) * normal.x + (p.y - pt.y) * normal.y); };
    Poly out;
    for (size_t i = 0; i < poly.size(); ++i) {
        const Vec2 a = poly[i], b = poly[(i + 1) % poly.size()];
        const double da = dist(a), db = dist(b);
        if (da >= 0) out.push_back(a);
        if ((da >= 0) != (db >= 0)) {
            const double f = da / (da - db);
            out.push_back({a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f});
        }
    }
    return out;
}

// Fills `poly` (convex) minus the strips, as a few convex pieces.
void fillClipped(const Canvas& v, const Poly& poly, const std::vector<JointPose>& strips, ImU32 col) {
    std::vector<Poly> pieces{poly};
    for (const JointPose& s : strips) {
        const Vec2 d{std::cos(s.angle), std::sin(s.angle)}, n{-d.y, d.x};
        const double halfW = train::kTrackBodyWidth / 2;
        const Vec2 end{s.pos.x + d.x * train::kTrimStripLength, s.pos.y + d.y * train::kTrimStripLength};
        const Vec2 left{s.pos.x + n.x * halfW, s.pos.y + n.y * halfW};
        const Vec2 right{s.pos.x - n.x * halfW, s.pos.y - n.y * halfW};
        // The strip's four sides, with the normal pointing into it.
        const struct { Vec2 pt, in; } sides[] = {{s.pos, d}, {end, {-d.x, -d.y}}, {left, {-n.x, -n.y}}, {right, n}};
        std::vector<Poly> next;
        for (Poly& piece : pieces) {
            for (const auto& side : sides) {
                Poly outside = clipHalf(piece, side.pt, side.in, false);
                if (outside.size() >= 3) next.push_back(std::move(outside));
                piece = clipHalf(piece, side.pt, side.in, true);
                if (piece.size() < 3) break;
            }
        }
        pieces = std::move(next);
    }
    for (const Poly& piece : pieces) {
        std::vector<ImVec2> pts;
        for (Vec2 p : piece) pts.push_back(v.toScreen(p));
        v.dl->AddConvexPolyFilled(pts.data(), static_cast<int>(pts.size()), col);
    }
}

// Like strokePath, but with the strips cut out: the stroke as short quads along the path. Neighbouring
// quads would show seams with antialiasing, so it is off for them.
void strokeClipped(const Canvas& v, const TrackPath& tp, float offset, float width, ImU32 col) {
    constexpr double kQuadLength = 1.0;
    const double length = tp.path.length();
    const int n = std::max(1, static_cast<int>(std::ceil(length / kQuadLength)));
    const double half = std::max<double>(width, v.minStroke) / 2;
    auto edge = [&](int i, double side) {
        const double t = static_cast<double>(i) / n;
        const double h = tp.path.headingAt(t);
        const Vec2 p = tp.path.pointAt(t), nrm{-std::sin(h), std::cos(h)};
        const double o = offset + side * half;
        return Vec2{p.x + nrm.x * o, p.y + nrm.y * o};
    };
    const ImDrawListFlags saved = v.dl->Flags;
    v.dl->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int i = 0; i < n; ++i) {
        fillClipped(v, {edge(i, 1), edge(i + 1, 1), edge(i + 1, -1), edge(i, -1)}, tp.strips, col);
    }
    v.dl->Flags = saved;
}

// The track of a piece with no path, in its local frame: from joint A into the piece.
Path stubOf(const train::PieceType& type) {
    const train::Joint& a = type.joints.front();
    return Path::line(a.pos, {a.pos.x - type.stubLength * std::cos(a.angle),
                              a.pos.y - type.stubLength * std::sin(a.angle)});
}

// Calls f(piece index, tracks) with the track of each placed piece that has any, in world
// coordinates: its paths, each once, from its lower joint (on a switch, the root), or, for a piece
// with no path, its stub.
template <typename F>
void forEachPieceTrack(const Layout& layout, F&& f) {
    const auto& pieces = layout.pieces();
    std::vector<TrackPath> paths;
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        paths.clear();
        const train::PieceType& type = layout.typeOf(i);
        if (type.stubLength > 0) paths.push_back({train::toWorld(pieces[i], stubOf(type)), {}});
        for (const auto& [key, path] : type.paths) {
            if (key.first >= key.second) continue;
            TrackPath tp{train::toWorld(pieces[i], path), {}};
            for (const train::Trim& trim : type.trims) {
                if (trim.path == key) tp.strips.push_back(layout.jointPose({i, trim.joint}));
            }
            paths.push_back(std::move(tp));
        }
        if (!paths.empty()) f(i, paths);
    }
}

// Calls f(piece index, track) for each track of each placed piece.
template <typename F>
void forEachPath(const Layout& layout, F&& f) {
    forEachPieceTrack(layout, [&](int i, const std::vector<TrackPath>& paths) {
        for (const TrackPath& tp : paths) f(i, tp);
    });
}

// A stroke along the path (the ballast), with its trim strips cut out. Rails are not trimmed: the
// trim is of the body, the ballast bed and its sleepers (spec, "End faces").
void stroke(const Canvas& v, const TrackPath& tp, float offset, float width, ImU32 col) {
    if (tp.strips.empty()) strokePath(v, tp.path, offset, width, col);
    else strokeClipped(v, tp, offset, width, col);
}

// The image each placed piece is drawn from, by piece index, null for a piece drawn procedurally.
std::vector<const TrackImage*> imagesByPiece(const Layout& layout, const TrackImages& images) {
    std::vector<const TrackImage*> out;
    for (const train::PlacedPiece& p : layout.pieces()) {
        const auto it = images.find(p.typeId);
        out.push_back(it == images.end() ? nullptr : &it->second);
    }
    return out;
}

// Draws the piece's image, its joint A on the piece's joint A.
void drawImage(const Canvas& v, const Layout& layout, int piece, const TrackImage& image) {
    const train::ImageCorners c = train::placeImage(image.image, layout.jointPose({piece, 0}));
    v.dl->AddImageQuad(image.texture, v.toScreen(c.topLeft), v.toScreen(c.topRight),
                       v.toScreen(c.bottomRight), v.toScreen(c.bottomLeft));
}

// The calibration overlay of an image-drawn piece: its procedural rails, the outline of its Body
// (the track body, kTrackBodyWidth wide, along each path and closed across its ends) and a tick
// across each joint, with a short stem pointing out of it.
void drawOverlay(const Canvas& v, const Layout& layout, int piece,
                 const std::vector<TrackPath>& paths) {
    const float thin = v.stroke(0);
    const float halfBody = static_cast<float>(train::kTrackBodyWidth / 2);
    for (const TrackPath& tp : paths) {
        for (float side : {-1.0f, 1.0f}) {
            strokePath(v, tp.path, side * kRailOffset, 0, kOverlayRail);
            strokePath(v, tp.path, side * halfBody, 0, kOverlayBody);
        }
        for (double t : {0.0, 1.0}) {
            const double h = tp.path.headingAt(t);
            const Vec2 p = tp.path.pointAt(t), n{-std::sin(h), std::cos(h)};
            v.dl->AddLine(v.toScreen({p.x + n.x * halfBody, p.y + n.y * halfBody}),
                          v.toScreen({p.x - n.x * halfBody, p.y - n.y * halfBody}), kOverlayBody,
                          thin);
        }
    }
    const int joints = static_cast<int>(layout.typeOf(piece).joints.size());
    for (int j = 0; j < joints; ++j) {
        const JointPose jp = layout.jointPose({piece, j});
        const Vec2 d{std::cos(jp.angle), std::sin(jp.angle)}, n{-d.y, d.x};
        const double half = kJointTickAcross / 2;
        v.dl->AddLine(v.toScreen({jp.pos.x + n.x * half, jp.pos.y + n.y * half}),
                      v.toScreen({jp.pos.x - n.x * half, jp.pos.y - n.y * half}), kOverlayJoint,
                      thin);
        v.dl->AddLine(v.toScreen(jp.pos),
                      v.toScreen({jp.pos.x + d.x * kJointTickOut, jp.pos.y + d.y * kJointTickOut}),
                      kOverlayJoint, thin);
    }
}

}  // namespace

void drawTrack(const DrawTarget& target, const Layout& layout, const TrackImages& images,
               bool overlay) {
    const Canvas v(target);
    const std::vector<const TrackImage*> imageOf = imagesByPiece(layout, images);
    auto fromImage = [&](int piece) { return imageOf[piece] != nullptr; };

    forEachPath(layout, [&](int i, const TrackPath& tp) {
        if (fromImage(i)) return;
        stroke(v, tp, 0, static_cast<float>(train::kTrackBodyWidth), kBallast);
    });

    // Pieces drawn from an image: over the ballast (so a neighbour's ballast doesn't cover the
    // image's), under the sleepers, rails, buffer beams and joiners.
    for (int i = 0; i < static_cast<int>(layout.pieces().size()); ++i) {
        if (const TrackImage* image = imageOf[i]) drawImage(v, layout, i, *image);
    }

    // Sleepers are spaced from the start of each path, at one pitch per piece: a switch's routes
    // share their root, so there their sleepers coincide and look like one track.
    forEachPieceTrack(layout, [&](int i, const std::vector<TrackPath>& paths) {
        if (fromImage(i)) return;
        double shortest = paths.front().path.length();
        for (const TrackPath& tp : paths) shortest = std::min(shortest, tp.path.length());
        const double pitch = shortest / std::max(1.0, std::floor(shortest / kSleeperPitch));
        for (const TrackPath& tp : paths) {
            const Path& path = tp.path;
            const double length = path.length();
            for (int i = 0; (i + 0.5) * pitch < length; ++i) {
                double t = (i + 0.5) * pitch / length;
                double h = path.headingAt(t);
                const Vec2 dir{std::cos(h), std::sin(h)}, c = path.pointAt(t);
                fillClipped(v, rectCorners(c, dir, kSleeperAlong, kSleeperAcross), tp.strips, kSleeper);
            }
        }
    });

    // An image-drawn piece's rails are the image's: procedural ones would hide them (the overlay
    // shows thin ones instead).
    forEachPath(layout, [&](int i, const TrackPath& tp) {
        if (fromImage(i)) return;
        strokePath(v, tp.path, kRailOffset, kRailWidth, kRail);
        strokePath(v, tp.path, -kRailOffset, kRailWidth, kRail);
    });

    // The bumper beam of a buffer stop, just beyond the end of its stub.
    const auto& pieces = layout.pieces();
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        const train::PieceType& type = layout.typeOf(i);
        if (type.stubLength <= 0) continue;
        const Path stub = train::toWorld(pieces[i], stubOf(type));
        const double h = stub.headingAt(1);
        const Vec2 dir{std::cos(h), std::sin(h)}, end = stub.pointAt(1);
        fillRect(v, {end.x + dir.x * kBeamDepth / 2, end.y + dir.y * kBeamDepth / 2}, dir,
                 kBeamDepth, kBeamAcross, kBeam);
    }

    // One rail joiner per rail for each connected joint pair, drawn once.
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

    if (overlay) {
        forEachPieceTrack(layout, [&](int i, const std::vector<TrackPath>& paths) {
            if (fromImage(i) && imageOf[i]->calibrating) drawOverlay(v, layout, i, paths);
        });
    }
}

void drawDriveBoxes(const DrawTarget& target, const Layout& layout) {
    const Canvas v(target);
    for (const train::DriveBoxRef ref : train::driveBoxRefs(layout)) {
        const auto box = train::driveBoxPose(layout, ref);
        const Vec2 dir{std::cos(box->angle), std::sin(box->angle)};
        fillRect(v, box->centre, dir, train::kDriveBoxLength, train::kDriveBoxWidth,
                 kDriveBoxColour);
        fillRect(v, *train::driveKnob(layout, ref), dir, train::kDriveKnobSize,
                 train::kDriveKnobSize, kKnobColour);
    }
}

void drawLocomotive(const DrawTarget& target, const Layout& layout, const train::Locomotive& loco) {
    const Canvas v(target);
    train::Pose body = train::bodyPose(train::poseAt(layout, loco.rear).pos,
                                       train::poseAt(layout, loco.front).pos);
    Vec2 dir{std::cos(body.heading), std::sin(body.heading)};
    // The 1 mm outline is centred on the 190 x 36 mm body's edge, as in the prototype.
    fillRect(v, body.pos, dir, kBodyLength + kOutline, kBodyWidth + kOutline, kOutlineColour);
    fillRect(v, body.pos, dir, kBodyLength - kOutline, kBodyWidth - kOutline, kBodyColour);
    Vec2 cab{body.pos.x + dir.x * kCabOffset, body.pos.y + dir.y * kCabOffset};
    fillRect(v, cab, dir, kCabLength, kCabWidth, kCabColour);
}
