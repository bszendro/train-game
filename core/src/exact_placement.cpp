// Exact placement: one anchor placed absolutely, every other piece attached by a joint, and every
// connection checked by exact equality (ADR-0003). The exact poses are computed and checked first;
// the Layout then gets the pieces at their double poses.
#include <numbers>
#include <unordered_map>

#include "placement.hpp"
#include "train/exact_catalog.hpp"

namespace train {

namespace {

constexpr double kStep = std::numbers::pi / kHalfTurn;  // 15 degrees

ExactNumber coefficients(const nlohmann::json& j) {
    if (!j.is_array() || j.size() != 4)
        throw LayoutError("anchor 'at' must be [[a, b, c, d], [a, b, c, d]]");
    std::int64_t c[4];
    for (int i = 0; i < 4; ++i) {
        if (!j[i].is_number_integer())
            throw LayoutError("anchor 'at' coefficients must be integers (eighths of a mm), got " + j[i].dump());
        c[i] = j[i].get<std::int64_t>();
    }
    return ExactNumber::fromEighths(c[0], c[1], c[2], c[3]);
}

ExactPlacement anchorPlacement(const nlohmann::json& a) {
    if (!a.is_object() || !a.contains("at") || !a["at"].is_array() || a["at"].size() != 2 ||
        !a.contains("heading"))
        throw LayoutError("anchor must be {\"at\": [[a, b, c, d], [a, b, c, d]], \"heading\": k}");
    const nlohmann::json& h = a["heading"];
    if (!h.is_number_integer() || h.get<int>() < 0 || h.get<int>() >= kHeadings)
        throw LayoutError("anchor heading " + h.dump() + " must be an integer from 0 to 23");
    return {{coefficients(a["at"][0]), coefficients(a["at"][1])}, h.get<int>()};
}

class ExactPlacer : public Placer {
public:
    Layout place(const Catalog& catalog, const std::vector<PieceSpec>& pieces,
                 const std::vector<ConnectionSpec>& connections) const override {
        const ExactJointTable& table = exactJoints();
        std::vector<ExactPlacement> placements;
        std::vector<std::vector<bool>> taken;
        std::unordered_map<std::string, int> ids;
        std::vector<std::pair<JointRef, JointRef>> made;

        auto name = [&](int i) {
            return pieces[i].id.empty() ? std::to_string(i) : "'" + pieces[i].id + "'";
        };
        auto describe = [&](JointRef j) {
            return "piece " + name(j.piece) + " (" + pieces[j.piece].type + ") joint " +
                   static_cast<char>('A' + j.joint);
        };
        auto pose = [&](JointRef j) {
            return placedJoint(placements[j.piece], table.at(pieces[j.piece].type)[j.joint]);
        };
        auto ref = [&](const JointSpec& j) {
            auto it = ids.find(j.piece);
            if (it == ids.end()) throw LayoutError("unknown piece id '" + j.piece + "'");
            checkJointOf(catalog, pieces[it->second].type, j.joint);
            return JointRef{it->second, j.joint};
        };
        auto join = [&](JointRef a, JointRef b) {
            for (JointRef j : {a, b})
                if (taken[j.piece][j.joint])
                    throw LayoutError(describe(j) + " is already connected");
            taken[a.piece][a.joint] = taken[b.piece][b.joint] = true;
            made.push_back({a, b});
        };

        for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
            const PieceSpec& p = pieces[i];
            if (p.at)
                throw LayoutError("piece " + name(i) + " (" + p.type +
                                  ") has 'at': in the exact track system only the anchor has an absolute pose");
            if (p.anchor && p.hasAttach)
                throw LayoutError("piece " + name(i) + " (" + p.type + ") has both 'anchor' and 'attach'");
            const auto& joints = table.at(p.type);
            if (p.anchor) {
                if (i != 0)
                    throw LayoutError("piece " + name(i) + " (" + p.type +
                                      ") is a second anchor: only the first piece has 'anchor'");
                placements.push_back(anchorPlacement(*p.anchor));
                taken.emplace_back(joints.size(), false);
            } else {
                if (i == 0) throw LayoutError("first piece must use 'anchor'");
                checkJointOf(catalog, p.type, p.attachJoint);
                JointRef to{};
                if (p.to) {
                    to = ref(*p.to);
                } else {
                    int prev = i - 1;
                    int first = pieces[prev].anchor ? 1 : 0;  // the anchor's joint A is not offered
                    int n = static_cast<int>(taken[prev].size());
                    int free = first;
                    while (free < n && taken[prev][free]) ++free;
                    if (free >= n)
                        throw LayoutError("attach without a target: previous piece has no free joint");
                    to = {prev, free};
                }
                if (taken[to.piece][to.joint])
                    throw LayoutError("target " + describe(to) + " is already connected");
                placements.push_back(attachJoint(joints[p.attachJoint], pose(to)));
                taken.emplace_back(joints.size(), false);
                join({i, p.attachJoint}, to);
            }
            if (!p.id.empty()) ids[p.id] = i;
        }
        for (const ConnectionSpec& c : connections) {
            JointRef a = ref(c.first), b = ref(c.second);
            ExactPose pa = pose(a), pb = pose(b);
            if (!connectsExactly(pa, pb)) {
                Vec2 da = pa.position.toVec2(), db = pb.position.toVec2();
                throw LayoutError(describe(a) + " and " + describe(b) + " do not meet exactly: " +
                                  (pa.position == pb.position ? "same position" : "positions differ by (" +
                                   std::to_string(db.x - da.x) + ", " + std::to_string(db.y - da.y) + ") mm") +
                                  ", headings " + std::to_string(pa.heading * 15) + " and " +
                                  std::to_string(pb.heading * 15) + " degrees (they must be opposite)");
            }
            join(a, b);
        }

        // The exact poses are final; the Layout gets them as doubles.
        Layout layout(catalog);
        for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
            Vec2 at = placements[i].position.toVec2();
            int index = layout.placeAt(pieces[i].type, at.x, at.y, placements[i].rotation * kStep,
                                       pieces[i].state, pieces[i].id);
            layout.setFlipDriveBox(index, pieces[i].flipDriveBox);
        }
        for (auto& [a, b] : made) layout.connect(a, b);
        return layout;
    }
};

}  // namespace

std::shared_ptr<const Placer> exactPlacer() { return std::make_shared<ExactPlacer>(); }

}  // namespace train
