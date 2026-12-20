// Exact placement: one anchor placed absolutely, every other piece attached by one of its joints
// (by default A, on the previous piece's first free joint), and every connection checked by exact equality (ADR-0003). The exact poses are computed and
// checked first; the Layout then gets the pieces at their double poses.
#include <limits>
#include <unordered_map>

#include "placement.hpp"
#include "train/exact_catalog.hpp"

namespace train {

namespace {

constexpr double kHeadingStep = kPi / kHalfTurn;  // 15 degrees

char letter(int joint) { return static_cast<char>('A' + joint); }

// An integer coefficient of an anchor position, in eighths of a mm.
std::int64_t coefficient(const nlohmann::json& j) {
    if (!j.is_number_integer() ||
        (j.is_number_unsigned() && j.get<std::uint64_t>() > std::numeric_limits<std::int64_t>::max()))
        throw LayoutError("anchor 'at' coefficients must be integers (eighths of a mm) that fit in 64 bits, got " +
                          j.dump());
    return j.get<std::int64_t>();
}

ExactNumber coefficients(const nlohmann::json& j) {
    if (!j.is_array() || j.size() != 4)
        throw LayoutError("anchor 'at' must be [[a, b, c, d], [a, b, c, d]]");
    return ExactNumber::fromEighths(coefficient(j[0]), coefficient(j[1]), coefficient(j[2]), coefficient(j[3]));
}

// The anchor's heading index, 0 to 23; anything else (a float, a number too big for an int) is
// reported, never truncated.
int headingIndex(const nlohmann::json& h) {
    bool ok = h.is_number_integer();
    if (ok && h.is_number_unsigned()) ok = h.get<std::uint64_t>() < kHeadings;
    else if (ok) ok = h.get<std::int64_t>() >= 0 && h.get<std::int64_t>() < kHeadings;
    if (!ok) throw LayoutError("anchor heading " + h.dump() + " must be an integer from 0 to 23");
    return h.get<int>();
}

ExactPlacement anchorPlacement(const nlohmann::json& a) {
    if (!a.is_object() || !a.contains("at") || !a["at"].is_array() || a["at"].size() != 2 ||
        !a.contains("heading"))
        throw LayoutError("anchor must be {\"at\": [[a, b, c, d], [a, b, c, d]], \"heading\": k}");
    return {{coefficients(a["at"][0]), coefficients(a["at"][1])}, headingIndex(a["heading"])};
}

// One run of the placement: the pieces' exact placements and the joints taken so far.
class Build {
public:
    Build(const Catalog& catalog, const ExactJointTable& table, const std::vector<PieceSpec>& pieces)
        : catalog_(catalog), table_(table), pieces_(pieces) {}

    void placePiece(int i) {
        const PieceSpec& p = pieces_[i];
        if (p.at)
            throw LayoutError(describe(i, p.attachJoint) +
                              " has 'at': in the exact track system only the anchor has an absolute pose");
        if (p.anchor && p.hasAttach)
            throw LayoutError(describe(i, p.attachJoint) + " has both 'anchor' and 'attach'");
        if (p.anchor) placeAnchor(i);
        else attach(i);
        if (!p.id.empty()) ids_[p.id] = i;
    }

    void connect(const ConnectionSpec& c) {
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
    Layout layout() const {
        Layout layout(catalog_);
        for (int i = 0; i < static_cast<int>(pieces_.size()); ++i) {
            Vec2 at = placements_[i].position.toVec2();
            int index = layout.placeAt(pieces_[i].type, at.x, at.y, placements_[i].rotation * kHeadingStep,
                                       pieces_[i].state, pieces_[i].id);
            layout.setFlipDriveBox(index, pieces_[i].flipDriveBox);
        }
        for (const auto& [a, b] : made_) layout.connect(a, b);
        return layout;
    }

private:
    std::string name(int i) const {
        return pieces_[i].id.empty() ? std::to_string(i) : "'" + pieces_[i].id + "'";
    }
    std::string describe(int piece, int joint) const {
        return "piece " + name(piece) + " (" + pieces_[piece].type + ") joint " + letter(joint);
    }
    std::string describe(JointRef j) const { return describe(j.piece, j.joint); }

    // Exact arithmetic that overflows is a load error naming where it happened.
    template <typename F>
    auto guarded(const std::string& where, F&& f) const {
        try {
            return f();
        } catch (const ExactError& e) {
            throw LayoutError(where + ": " + e.what() + " (the anchor's coefficients are too large)");
        }
    }

    ExactPose pose(JointRef j) const {
        return guarded(describe(j), [&] {
            return placedJoint(placements_[j.piece], table_.at(pieces_[j.piece].type)[j.joint]);
        });
    }

    JointRef ref(const JointSpec& j) const {
        auto it = ids_.find(j.piece);
        if (it == ids_.end()) throw LayoutError("unknown piece id '" + j.piece + "'");
        checkJointOf(catalog_, pieces_[it->second].type, j.joint);
        return {it->second, j.joint};
    }

    void join(JointRef a, JointRef b) {
        for (JointRef j : {a, b})
            if (taken_[j.piece][j.joint]) throw LayoutError(describe(j) + " is already connected");
        taken_[a.piece][a.joint] = taken_[b.piece][b.joint] = true;
        made_.push_back({a, b});
    }

    void placeAnchor(int i) {
        const PieceSpec& p = pieces_[i];
        if (i != 0)
            throw LayoutError(describe(i, 0) + " is a second anchor: only the first piece has 'anchor'");
        placements_.push_back(anchorPlacement(*p.anchor));
        taken_.emplace_back(table_.at(p.type).size(), false);
    }

    // With no "to", a piece attaches to the previous piece's first free joint, A first, but past
    // the anchor's A (as Fleischmann skips the A of a piece placed with 'at').
    JointRef firstFreeJointBefore(int i) const {
        const int prev = i - 1;
        const std::vector<bool>& taken = taken_[prev];
        for (int j = pieces_[prev].anchor ? 1 : 0; j < static_cast<int>(taken.size()); ++j)
            if (!taken[j]) return {prev, j};
        throw LayoutError("piece " + name(i) + " (" + pieces_[i].type + ") has no \"to\" and the previous piece " +
                          name(prev) + " (" + pieces_[prev].type + ") has no free joint");
    }

    // Every piece but the anchor attaches one of its joints (A unless named) to a placed joint
    // (the previous piece's first free one unless named).
    void attach(int i) {
        const PieceSpec& p = pieces_[i];
        if (i == 0) throw LayoutError("first piece must use 'anchor'");
        checkJointOf(catalog_, p.type, p.attachJoint);
        const JointRef to = p.to ? ref(*p.to) : firstFreeJointBefore(i);
        if (taken_[to.piece][to.joint]) throw LayoutError("target " + describe(to) + " is already connected");
        const ExactPose target = pose(to);
        placements_.push_back(guarded(describe(i, p.attachJoint) + " on " + describe(to), [&] {
            return attachJoint(table_.at(p.type)[p.attachJoint], target);
        }));
        taken_.emplace_back(table_.at(p.type).size(), false);
        join({i, p.attachJoint}, to);
    }

    const Catalog& catalog_;
    const ExactJointTable& table_;
    const std::vector<PieceSpec>& pieces_;
    std::vector<ExactPlacement> placements_;
    std::vector<std::vector<bool>> taken_;
    std::unordered_map<std::string, int> ids_;
    std::vector<std::pair<JointRef, JointRef>> made_;
};

class ExactPlacer : public Placer {
public:
    explicit ExactPlacer(ExactJointTable joints) : joints_(std::move(joints)) {}

    Layout place(const Catalog& catalog, const std::vector<PieceSpec>& pieces,
                 const std::vector<ConnectionSpec>& connections) const override {
        Build build(catalog, joints_, pieces);
        for (int i = 0; i < static_cast<int>(pieces.size()); ++i) build.placePiece(i);
        for (const ConnectionSpec& c : connections) build.connect(c);
        return build.layout();
    }

private:
    ExactJointTable joints_;
};

}  // namespace

std::shared_ptr<const Placer> exactPlacer(ExactJointTable joints) {
    return std::make_shared<ExactPlacer>(std::move(joints));
}

}  // namespace train
