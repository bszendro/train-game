// The exact system's catalog: its joints, paths, states, bodies and drive boxes. Checked against
// the spec's table (spec.md, Piece types), never against Fleischmann's catalog.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <vector>

#include "tolerance.hpp"
#include "train/drive_box.hpp"
#include "train/exact_catalog.hpp"
#include "train/exact_pose.hpp"

using namespace train;
using namespace train::testing;
using Catch::Matchers::WithinAbs;

namespace {

ExactNumber E(std::int64_t a, std::int64_t b = 0, std::int64_t c = 0, std::int64_t d = 0) {
    return ExactNumber::fromEighths(a, b, c, d);
}
ExactNumber mm(std::int64_t v) { return ExactNumber::fromMm(v); }
ExactPose J(ExactNumber x, ExactNumber y, int h) { return ExactPose({x, y}, h); }

// The spec's table, in eighths of a mm, joints in order A, B, C, D.
std::map<std::string, std::vector<ExactPose>> specTable() {
    const ExactPose a = J(mm(0), mm(0), 12);
    const ExactNumber h = E(2000, 0, -1000);          // 250 - 125 sqrt3
    const ExactNumber r1y = E(2852, 0, -1426);        // 713/2 - (713/4) sqrt3
    const ExactNumber bwCx = E(5426, 0, -2000);       // 2713/4 - 250 sqrt3
    return {
        {"G250", {a, J(mm(250), mm(0), 0)}},
        {"R1-30", {a, J(E(1426), r1y, 2)}},
        {"R1-15", {a, J(E(0, -713, 0, 713), E(2852, -713, 0, -713), 1)}},
        {"R2-30", {a, J(E(3426, 0, -1000), E(9852, 0, -5426), 2)}},
        {"R2-15", {a, J(E(0, -3213, 0, 2213), E(6852, -213, -2000, -1213), 1)}},
        {"GK15L", {a, J(mm(250), h, 1)}},
        {"GK15R", {a, J(mm(250), -h, -1)}},
        {"W15L", {a, J(mm(250), mm(0), 0), J(mm(250), h, 1)}},
        {"W15R", {a, J(mm(250), mm(0), 0), J(mm(250), -h, -1)}},
        {"DW15", {a, J(mm(250), mm(0), 0), J(mm(250), h, 1), J(mm(250), -h, -1)}},
        {"DKW15", {a, J(mm(250), mm(0), 0), J(mm(0), -h, 13), J(mm(250), h, 1)}},
        {"X15", {a, J(mm(250), mm(0), 0), J(mm(0), -h, 13), J(mm(250), h, 1)}},
        {"BW30L", {a, J(E(1426), r1y, 2), J(bwCx, r1y, 2)}},
        {"BW30R", {a, J(E(1426), -r1y, -2), J(bwCx, -r1y, -2)}},
        {"P", {a}},
    };
}

}  // namespace

TEST_CASE("every joint of every exact piece type is exactly the spec's table value") {
    const auto& joints = exactJoints();
    const auto table = specTable();
    REQUIRE(joints.size() == table.size());
    for (const auto& [id, expected] : table) {
        INFO(id);
        REQUIRE(joints.count(id) == 1);
        REQUIRE(joints.at(id).size() == expected.size());
        for (std::size_t j = 0; j < expected.size(); ++j) {
            INFO("joint " << j);
            REQUIRE(joints.at(id)[j] == expected[j]);
        }
    }
}

TEST_CASE("the prototype's known values come out exactly") {
    // D = 500 - 250 sqrt3 = 2h; R2 = R1 + D = 1713/2 - 250 sqrt3
    ExactNumber h = mm(125) * (mm(2) - E(0, 0, 8));
    REQUIRE(h == E(2000, 0, -1000));
    ExactNumber D = h * mm(2);
    REQUIRE(D == E(4000, 0, -2000));
    REQUIRE(E(2852) + D == E(6852, 0, -2000));
    // R1-30 B, from the spec: (713/4, 713/2 - (713/4) sqrt3), i.e. (r sin 30, r - r cos 30).
    ExactNumber r1 = E(2852);
    REQUIRE(r1 * exactSin(2) == E(1426));
    REQUIRE(r1 - r1 * exactCos(2) == E(2852, 0, -1426));
}

TEST_CASE("every joint of every exact piece type, turned to each of the 24 headings, stays on the 1/8 grid") {
    // The exact types hold only 1/8 coefficients, so an off-grid result would throw.
    for (const auto& [id, joints] : exactJoints())
        for (std::size_t j = 0; j < joints.size(); ++j)
            for (int k = 0; k < kHeadings; ++k) {
                INFO(id << " joint " << j << " heading " << k);
                ExactVec r;
                REQUIRE_NOTHROW(r = rotate(k, joints[j].position));
                // And turning back gives the joint again, exactly.
                REQUIRE(rotate(-k, r) == joints[j].position);
            }
}

namespace {

using Key = std::pair<int, int>;

const Catalog& catalog() {
    static const Catalog c = exactCatalog();
    return c;
}

double angleOf(int heading) { return heading * std::numbers::pi / 12; }

// The branch that leaves A heading 0 and reaches (250, h) heading 15 degrees: an arc of radius r
// turning 15 degrees, then a straight of length l. Solves
//   r sin 15 + l cos 15 = 250,  r (1 - cos 15) + l sin 15 = h.
struct ArcThenLine {
    double radius, line;
};
ArcThenLine branchArcThenLine() {
    const double a = std::numbers::pi / 12, h = 250 - 125 * std::sqrt(3.0);
    const double det = std::sin(a) * std::sin(a) - std::cos(a) * (1 - std::cos(a));
    return {(250 * std::sin(a) - std::cos(a) * h) / det, (std::sin(a) * h - (1 - std::cos(a)) * 250) / det};
}

}  // namespace

TEST_CASE("the catalog holds exactly the exact piece types, with the exact joints as double geometry") {
    const auto table = specTable();
    REQUIRE(catalog().size() == table.size());
    for (const auto& [id, joints] : exactJoints()) {
        INFO(id);
        REQUIRE(catalog().count(id) == 1);
        const PieceType& t = catalog().at(id);
        REQUIRE(t.id == id);
        REQUIRE(t.joints.size() == joints.size());
        for (std::size_t j = 0; j < joints.size(); ++j) {
            requireNear(t.joints[j].pos, joints[j].position.toVec2());
            requireSameAngle(t.joints[j].angle, angleOf(joints[j].heading));
        }
    }
}

TEST_CASE("each piece type has the paths of its routes, and no others") {
    const std::map<std::string, std::vector<Key>> expected = {
        {"G250", {{0, 1}}},  {"R1-30", {{0, 1}}},  {"R1-15", {{0, 1}}},  {"R2-30", {{0, 1}}},
        {"R2-15", {{0, 1}}}, {"GK15L", {{0, 1}}},  {"GK15R", {{0, 1}}},  {"W15L", {{0, 1}, {0, 2}}},
        {"W15R", {{0, 1}, {0, 2}}}, {"DW15", {{0, 1}, {0, 2}, {0, 3}}},
        {"DKW15", {{0, 1}, {2, 3}, {0, 3}, {1, 2}}}, {"X15", {{0, 1}, {2, 3}}},
        {"BW30L", {{0, 1}, {0, 2}}}, {"BW30R", {{0, 1}, {0, 2}}}, {"P", {}}};
    for (const auto& [id, keys] : expected) {
        INFO(id);
        const PieceType& t = catalog().at(id);
        REQUIRE(t.paths.size() == 2 * keys.size());
        for (const Key& k : keys) {
            REQUIRE(t.paths.count(k) == 1);
            REQUIRE(t.paths.count({k.second, k.first}) == 1);
        }
    }
}

TEST_CASE("every path runs from its entry joint to its exit joint, tangent-continuous throughout") {
    for (const auto& [id, t] : catalog()) {
        for (const auto& [key, path] : t.paths) {
            INFO(id << " " << key.first << "->" << key.second);
            const Joint& from = t.joints[key.first];
            const Joint& to = t.joints[key.second];
            requireNear(path.pointAt(0), from.pos);
            requireNear(path.pointAt(1), to.pos);
            // Travel enters against the entry joint's outward heading and leaves along the exit's.
            requireSameAngle(path.headingAt(0), from.angle + std::numbers::pi);
            requireSameAngle(path.headingAt(1), to.angle);
            for (std::size_t i = 0; i + 1 < path.segments.size(); ++i) {
                const Segment &a = path.segments[i], &b = path.segments[i + 1];
                requireNear(a.pointAt(1), b.pointAt(0));
                requireSameAngle(a.headingAt(1), b.headingAt(0));
            }
        }
    }
}

TEST_CASE("the paths have the spec's shapes") {
    auto lengths = [](const char* id, int from, int to) {
        std::vector<double> out;
        for (const Segment& s : catalog().at(id).paths.at({from, to}).segments) out.push_back(s.length());
        return out;
    };
    auto kinds = [](const char* id, int from, int to) {
        std::vector<Segment::Kind> out;
        for (const Segment& s : catalog().at(id).paths.at({from, to}).segments) out.push_back(s.kind);
        return out;
    };
    using K = Segment::Kind;
    REQUIRE(kinds("G250", 0, 1) == std::vector<K>{K::Line});
    REQUIRE(lengths("G250", 0, 1)[0] == 250.0);
    REQUIRE(kinds("R1-30", 0, 1) == std::vector<K>{K::Arc});
    REQUIRE_THAT(catalog().at("R1-30").paths.at({0, 1}).segments[0].radius, WithinAbs(356.5, kTolerance));
    // the counter curve and every switch branch: an arc of about 949.5 then a 4.4 mm straight
    const ArcThenLine branch = branchArcThenLine();
    for (const char* id : {"GK15L", "W15R", "DW15", "DKW15"}) {
        const int to = std::string(id) == "DKW15" ? 3 : (std::string(id) == "DW15" ? 3 : (id[0] == 'G' ? 1 : 2));
        INFO(id);
        REQUIRE(kinds(id, 0, to) == std::vector<K>{K::Arc, K::Line});
        REQUIRE_THAT(catalog().at(id).paths.at({0, to}).segments[0].radius, WithinAbs(branch.radius, kTolerance));
        REQUIRE_THAT(lengths(id, 0, to)[1], WithinAbs(branch.line, kTolerance));
    }
    // the slip's diagonal is a straight line at 15 degrees
    REQUIRE(kinds("DKW15", 2, 3) == std::vector<K>{K::Line});
    REQUIRE_THAT(lengths("DKW15", 2, 3)[0], WithinAbs(250 / std::cos(std::numbers::pi / 12), kTolerance));
    // the curved switch: A->B an R1 arc; A->C a straight of D, then the same arc
    for (const char* id : {"BW30L", "BW30R"}) {
        INFO(id);
        REQUIRE(kinds(id, 0, 1) == std::vector<K>{K::Arc});
        REQUIRE(kinds(id, 0, 2) == std::vector<K>{K::Line, K::Arc});
        REQUIRE_THAT(lengths(id, 0, 2)[0], WithinAbs(500 - 250 * std::sqrt(3.0), kTolerance));
        REQUIRE_THAT(catalog().at(id).paths.at({0, 2}).segments[1].radius, WithinAbs(356.5, kTolerance));
    }
}

TEST_CASE("states: 0 is A to B, then A to C, then A to D, and the slip's are crossing and branch") {
    auto routes = [](const char* id) {
        std::vector<std::vector<int>> out;
        for (const State& s : catalog().at(id).states) out.push_back(s.route);
        return out;
    };
    using R = std::vector<std::vector<int>>;
    REQUIRE(routes("G250") == R{{1, 0}});
    REQUIRE(routes("R2-15") == R{{1, 0}});
    REQUIRE(routes("GK15R") == R{{1, 0}});
    REQUIRE(routes("W15L") == R{{1, 0, 0}, {2, 0, 0}});
    REQUIRE(routes("BW30R") == R{{1, 0, 0}, {2, 0, 0}});
    REQUIRE(routes("DW15") == R{{1, 0, 0, 0}, {2, 0, 0, 0}, {3, 0, 0, 0}});
    REQUIRE(routes("DKW15") == R{{1, 0, 3, 2}, {3, 2, 1, 0}});
    REQUIRE(catalog().at("DKW15").states[0].name == "crossing");
    REQUIRE(catalog().at("DKW15").states[1].name == "branch");
    REQUIRE(routes("X15") == R{{1, 0, 3, 2}});
    REQUIRE(routes("P") == R{{kDeadEnd}});
    REQUIRE(catalog().at("P").stubLength == 50.0);
}

namespace {

constexpr double kBody = kTrackBodyWidth;

using Poly = std::vector<Vec2>;

// A rectangle `length` long and `kBody` wide, starting at `p` and pointing along `angle`.
Poly strip(Vec2 p, double angle, double length) {
    const Vec2 t{std::cos(angle), std::sin(angle)}, n{-t.y, t.x};
    const double w = kBody / 2;
    Poly out;
    for (auto [u, v] : {std::pair{0.0, -w}, {length, -w}, {length, w}, {0.0, w}})
        out.push_back({p.x + u * t.x + v * n.x, p.y + u * t.y + v * n.y});
    return out;
}

// How far two convex polygons overlap (separating axis); <= 0 means they don't.
double overlapDepth(const Poly& P, const Poly& R) {
    double depth = 1e18;
    for (const Poly* poly : {&P, &R}) {
        for (std::size_t i = 0; i < poly->size(); ++i) {
            const Vec2 a = (*poly)[i], b = (*poly)[(i + 1) % poly->size()];
            Vec2 ax{a.y - b.y, b.x - a.x};
            const double len = std::hypot(ax.x, ax.y);
            ax = {ax.x / len, ax.y / len};
            auto range = [&](const Poly& q) {
                double lo = 1e18, hi = -1e18;
                for (Vec2 v : q) lo = std::min(lo, v.x * ax.x + v.y * ax.y), hi = std::max(hi, v.x * ax.x + v.y * ax.y);
                return std::pair{lo, hi};
            };
            auto [pl, ph] = range(P);
            auto [rl, rh] = range(R);
            depth = std::min(depth, std::min(ph, rh) - std::max(pl, rl));
        }
    }
    return depth;
}

double distToSegment(Vec2 q, Vec2 a, Vec2 b) {
    const double dx = b.x - a.x, dy = b.y - a.y;
    const double u = std::clamp(((q.x - a.x) * dx + (q.y - a.y) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
    return std::hypot(q.x - (a.x + u * dx), q.y - (a.y + u * dy));
}

std::vector<Vec2> samples(const Path& path, double step) {
    std::vector<Vec2> out;
    const int n = std::max(2, static_cast<int>(path.length() / step));
    for (int i = 0; i <= n; ++i) out.push_back(path.pointAt(static_cast<double>(i) / n));
    return out;
}

}  // namespace

TEST_CASE("the body width is 32.8 mm") { REQUIRE(kTrackBodyWidth == 32.8); }

TEST_CASE("neighbour clearance: pieces attached at two joints of one piece never overlap") {
    // Each neighbour's body is a kBody square starting at its joint and pointing away from the piece.
    for (const auto& [id, t] : catalog()) {
        for (std::size_t i = 0; i < t.joints.size(); ++i)
            for (std::size_t j = i + 1; j < t.joints.size(); ++j) {
                INFO(id << " joints " << i << " and " << j);
                REQUIRE(overlapDepth(strip(t.joints[i].pos, t.joints[i].angle, kBody),
                                     strip(t.joints[j].pos, t.joints[j].angle, kBody)) <= 1e-9);
            }
    }
}

TEST_CASE("end faces are clean, except the curved switches' B end, which declares a trim") {
    const double w = kBody / 2;
    for (const auto& [id, t] : catalog()) {
        const bool curvedSwitch = id == "BW30L" || id == "BW30R";
        // Only the curved switches declare a trim: strip ahead of B, from the route A -> C.
        REQUIRE(t.trims.size() == (curvedSwitch ? 1u : 0u));
        if (curvedSwitch) {
            REQUIRE(t.trims[0].joint == 1);
            REQUIRE(t.trims[0].path == Key{0, 2});
        }
        for (std::size_t j = 0; j < t.joints.size(); ++j) {
            const Joint& joint = t.joints[j];
            const Vec2 n{-std::sin(joint.angle), std::cos(joint.angle)};
            const Vec2 f0{joint.pos.x - w * n.x, joint.pos.y - w * n.y}, f1{joint.pos.x + w * n.x, joint.pos.y + w * n.y};
            for (const auto& [key, path] : t.paths) {
                if (key.first > key.second || key.first == static_cast<int>(j) || key.second == static_cast<int>(j)) continue;
                double clearance = 1e18;
                for (Vec2 q : samples(path, 0.05)) clearance = std::min(clearance, distToSegment(q, f0, f1) - w);
                const bool trimmed = !t.trims.empty() && t.trims[0].joint == static_cast<int>(j) && t.trims[0].path == key;
                INFO(id << " joint " << j << " route " << key.first << "->" << key.second << " clearance " << clearance);
                if (trimmed)
                    REQUIRE(clearance <= 0);  // a declared trim is needed
                else
                    REQUIRE(clearance > 0);
            }
        }
    }
}

namespace {

// Distance from a point to the drive box's rectangle (0 inside).
double distToBox(Vec2 q, const DriveBox& box) {
    const double dx = q.x - box.centre.x, dy = q.y - box.centre.y;
    const double u = dx * std::cos(box.angle) + dy * std::sin(box.angle);
    const double v = -dx * std::sin(box.angle) + dy * std::cos(box.angle);
    return std::hypot(std::max(std::abs(u) - 25.0, 0.0), std::max(std::abs(v) - 7.0, 0.0));
}

// The box's rectangle, as a polygon (50 x 14 mm: kDriveBoxLength, kDriveBoxWidth).
Poly boxPolygon(const DriveBox& box) {
    const Vec2 t{std::cos(box.angle), std::sin(box.angle)}, n{-t.y, t.x};
    Poly out;
    for (auto [u, v] : {std::pair{-25.0, -7.0}, {25.0, -7.0}, {25.0, 7.0}, {-25.0, 7.0}})
        out.push_back({box.centre.x + u * t.x + v * n.x, box.centre.y + u * t.y + v * n.y});
    return out;
}

}  // namespace

TEST_CASE("drive boxes: the switches and the slip have them, each selecting a state other than 0") {
    const std::map<std::string, std::vector<int>> expected = {
        {"W15L", {1}}, {"W15R", {1}}, {"DW15", {1, 2}}, {"DKW15", {1}}, {"BW30L", {1}}, {"BW30R", {1}}};
    for (const auto& [id, t] : catalog()) {
        INFO(id);
        std::vector<int> selects;
        for (const DriveBox& b : t.driveBoxes) selects.push_back(b.selects);
        auto it = expected.find(id);
        REQUIRE(selects == (it == expected.end() ? std::vector<int>{} : it->second));
        for (int s : selects) REQUIRE(s < static_cast<int>(t.states.size()));
    }
}

TEST_CASE("drive boxes lie clear of every route's body and of the trim strip, by more than the click slack") {
    for (const auto& [id, t] : catalog()) {
        for (std::size_t b = 0; b < t.driveBoxes.size(); ++b) {
            const DriveBox& box = t.driveBoxes[b];
            INFO(id << " box " << b);
            for (const auto& [key, path] : t.paths) {
                double nearest = 1e18;
                for (Vec2 q : samples(path, 0.25)) nearest = std::min(nearest, distToBox(q, box));
                INFO("route " << key.first << "->" << key.second << ", body edge to box " << nearest - kTrackBodyWidth / 2);
                REQUIRE(nearest - kTrackBodyWidth / 2 > kDriveBoxSlack);
            }
            for (const Trim& trim : t.trims) {
                const Joint& j = t.joints[trim.joint];
                REQUIRE(overlapDepth(boxPolygon(box), strip(j.pos, j.angle, 80.0)) < -kDriveBoxSlack);
            }
        }
    }
}

TEST_CASE("drive box positions (spec): mirrored to the branch side for the switches, on D's side for the slip") {
    auto box = [](const char* id, int i) { return catalog().at(id).driveBoxes.at(i); };
    requireNear(box("W15L", 0).centre, {60, -37});
    requireNear(box("W15R", 0).centre, {60, 37});
    requireNear(box("DW15", 0).centre, {60, 37});
    requireNear(box("DW15", 1).centre, {60, -37});
    requireNear(box("DKW15", 0).centre, {125, 40});
    // The curved switches': 37 mm outside the A -> B arc, 60 mm along it from A, on its convex side.
    const double along = 60 / 356.5, out = 356.5 + 37;
    requireNear(box("BW30L", 0).centre, {out * std::sin(along), 356.5 - out * std::cos(along)});
    requireNear(box("BW30R", 0).centre, {out * std::sin(along), -(356.5 - out * std::cos(along))});
}
