#include "train/exact_catalog.hpp"

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace train {

namespace {

const ExactNumber kZero;
const ExactNumber kR1 = ExactNumber::fromEighths(2852);                // 356.5 mm
// Half the track spacing, 125 tan 15 = 250 - 125 sqrt3, and the spacing D = 2h.
const ExactNumber kH = ExactNumber::fromEighths(2000, 0, -1000);
const ExactNumber kD = kH + kH;
const ExactNumber kR2 = kR1 + kD;                                      // concentric with R1
const ExactNumber kBase = ExactNumber::fromMm(250);

ExactPose rootJoint() { return ExactPose({kZero, kZero}, kHalfTurn); }

// A curve of `radius` turning left through k * 15 degrees.
std::vector<ExactPose> curve(const ExactNumber& radius, int k) {
    return {rootJoint(), ExactPose({radius * exactSin(k), radius - radius * exactCos(k)}, k)};
}

constexpr double kPi = std::numbers::pi;

double wrapAngle(double a) {
    while (a <= -kPi) a += 2 * kPi;
    while (a > kPi) a -= 2 * kPi;
    return a;
}

// An arc leaving `p` heading `th`, of radius `r` through `sweep` (signed); returns it and its end.
Segment arcFrom(Vec2 p, double th, double r, double sweep, Vec2& end) {
    const double n = sweep > 0 ? 1 : -1;
    const Vec2 centre{p.x - n * r * std::sin(th), p.y + n * r * std::cos(th)};
    const double a0 = th - n * kPi / 2;
    end = {centre.x + r * std::cos(a0 + sweep), centre.y + r * std::sin(a0 + sweep)};
    return Segment::arc(centre, r, a0, sweep);
}

// The path between two joints, fitted in floating point (the joints are exact, the path is only
// how a piece looks and the train runs): a line, an arc then a line, or a line then an arc. The
// prototype's biarc fallback is not needed by any piece in this catalogue.
Path fitPath(const Joint& from, const Joint& to) {
    const double th0 = from.angle + kPi, th1 = to.angle;
    const Vec2 p0 = from.pos, p1 = to.pos;
    const double phi = wrapAngle(th1 - th0);
    const double dx = p1.x - p0.x, dy = p1.y - p0.y;
    const double x = dx * std::cos(th0) + dy * std::sin(th0);
    const double y = -dx * std::sin(th0) + dy * std::cos(th0);
    if (std::abs(phi) < 1e-12) {
        if (std::abs(y) < 1e-9) return Path::line(p0, p1);
        throw std::logic_error("exact catalogue: no path fits between the joints");
    }
    const double n = phi > 0 ? 1 : -1, a = std::abs(phi);
    // An arc of radius R through phi and a straight of t: R sin a + t cos phi = x (arc first),
    // n R (1 - cos a) + t sin phi = y; with the straight first, the same without the cos/sin phi.
    for (bool arcFirst : {true, false}) {
        const double m00 = std::sin(a), m10 = n * (1 - std::cos(a));
        const double m01 = arcFirst ? std::cos(phi) : 1.0, m11 = arcFirst ? std::sin(phi) : 0.0;
        const double det = m00 * m11 - m01 * m10;
        if (std::abs(det) < 1e-12) continue;
        const double r = (x * m11 - m01 * y) / det;
        double t = (m00 * y - x * m10) / det;
        if (r <= 0 || t < -1e-9) continue;
        t = std::max(t, 0.0);
        Path path;
        path.segments.clear();
        Vec2 end;
        if (arcFirst) {
            path.segments.push_back(arcFrom(p0, th0, r, phi, end));
            if (t > 1e-9) path.segments.push_back(Segment::line(end, p1));
        } else {
            const Vec2 s{p0.x + t * std::cos(th0), p0.y + t * std::sin(th0)};
            if (t > 1e-9) path.segments.push_back(Segment::line(p0, s));
            path.segments.push_back(arcFrom(s, th0, r, phi, end));
        }
        return path;
    }
    throw std::logic_error("exact catalogue: no path fits between the joints");
}

PieceType build(const std::string& id, std::initializer_list<std::pair<int, int>> routes,
                std::vector<State> states) {
    PieceType t;
    t.id = id;
    for (const ExactPose& j : exactJoints().at(id)) t.joints.push_back({j.position.toVec2(), j.heading * kPi / 12});
    for (auto [from, to] : routes) t.addPath(from, to, fitPath(t.joints[from], t.joints[to]));
    t.states = std::move(states);
    return t;
}

}  // namespace

const ExactJointTable& exactJoints() {
    static const ExactJointTable table = [] {
        const ExactPose a = rootJoint();
        const ExactPose straight({kBase, kZero}, 0);
        const ExactPose left({kBase, kH}, 1), right({kBase, -kH}, -1);
        const ExactPose slipC({kZero, -kH}, kHalfTurn + 1);
        auto curvedSwitch = [&](int side) {
            const auto b = curve(kR1, 2)[1];
            const ExactVec bPos{b.position.x, side > 0 ? b.position.y : -b.position.y};
            const ExactPose bj(bPos, side * 2);
            return std::vector<ExactPose>{a, bj, ExactPose({bPos.x + kD, bPos.y}, side * 2)};
        };
        ExactJointTable t;
        t["G250"] = {a, straight};
        t["R1-30"] = curve(kR1, 2);
        t["R1-15"] = curve(kR1, 1);
        t["R2-30"] = curve(kR2, 2);
        t["R2-15"] = curve(kR2, 1);
        t["GK15L"] = {a, left};
        t["GK15R"] = {a, right};
        t["W15L"] = {a, straight, left};
        t["W15R"] = {a, straight, right};
        t["DW15"] = {a, straight, left, right};
        t["DKW15"] = {a, straight, slipC, left};
        t["X15"] = t["DKW15"];
        t["BW30L"] = curvedSwitch(1);
        t["BW30R"] = curvedSwitch(-1);
        t["P"] = {a};
        return t;
    }();
    return table;
}

Catalog exactCatalog() {
    using Routes = std::vector<int>;
    auto states = [](std::initializer_list<Routes> list) {
        std::vector<State> out;
        for (const Routes& r : list) out.push_back(State{r});
        return out;
    };
    Catalog c;
    auto add = [&c](PieceType t) { c[t.id] = std::move(t); };
    for (const char* id : {"G250", "R1-30", "R1-15", "R2-30", "R2-15", "GK15L", "GK15R"})
        add(build(id, {{0, 1}}, states({{1, 0}})));
    // Drive boxes follow the Fleischmann switches' conventions (centre, angle, track side, distance
    // from the track's centreline, state selected), each placed clear of every route's body.
    // A standard switch's box: beside the root half, 37 mm from the straight, away from the branch.
    for (auto [id, turn] : {std::pair{"W15L", 1.0}, std::pair{"W15R", -1.0}}) {
        PieceType t = build(id, {{0, 1}, {0, 2}}, states({{1, 0, 0}, {2, 0, 0}}));
        t.driveBoxes = {DriveBox{{60, -turn * 37}, 0, turn, 37}};
        add(std::move(t));
    }
    for (const char* id : {"BW30L", "BW30R"}) {
        PieceType t = build(id, {{0, 1}, {0, 2}}, states({{1, 0, 0}, {2, 0, 0}}));
        // The two routes are one circle moved D apart, so C's body crosses B's end face.
        t.trims = {Trim{1, {0, 2}}};
        // The box: on the convex side, 37 mm from the A -> B arc, 60 mm along it from A, far
        // from the trim strip ahead of B.
        const double turn = t.joints[1].pos.y > 0 ? 1 : -1, radius = 356.5;
        const double along = 60 / radius, out = radius + 37;
        t.driveBoxes = {DriveBox{{out * std::sin(along), turn * (radius - out * std::cos(along))},
                                 turn * along, turn, 37}};
        add(std::move(t));
    }
    {
        // One box per side, mirror images, each selecting the branch on its side.
        PieceType t = build("DW15", {{0, 1}, {0, 2}, {0, 3}}, states({{1, 0, 0, 0}, {2, 0, 0, 0}, {3, 0, 0, 0}}));
        t.driveBoxes = {DriveBox{{60, 37}, 0, -1, 37, 1}, DriveBox{{60, -37}, 0, 1, 37, 2}};
        add(std::move(t));
    }
    {
        // The slip's box: at the middle on D's side, 40 mm from the straight. At 37 it would be
        // within the click slack of the A -> D route's body.
        PieceType t = build("DKW15", {{0, 1}, {2, 3}, {0, 3}, {1, 2}},
                            {State{{1, 0, 3, 2}, "crossing"}, State{{3, 2, 1, 0}, "branch"}});
        t.driveBoxes = {DriveBox{{125, 40}, 0, -1, 40}};
        add(std::move(t));
    }
    add(build("X15", {{0, 1}, {2, 3}}, {State{{1, 0, 3, 2}, "crossing"}}));
    PieceType stop = build("P", {}, states({{kDeadEnd}}));
    stop.stubLength = 50;  // drawn 50 mm
    add(std::move(stop));
    return c;
}

}  // namespace train
