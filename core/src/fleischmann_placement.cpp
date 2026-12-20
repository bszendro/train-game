// Fleischmann placement: every piece by pose or attached, nothing checked (ADR-0002).
#include <numbers>
#include <unordered_map>

#include "placement.hpp"

namespace train {

namespace {

constexpr double kDegToRad = std::numbers::pi / 180.0;

class FleischmannPlacer : public Placer {
public:
    Layout place(const Catalog& catalog, const std::vector<PieceSpec>& pieces,
                 const std::vector<ConnectionSpec>& connections) const override {
        Layout layout(catalog);
        std::unordered_map<std::string, int> ids;
        auto ref = [&](const JointSpec& j) {
            auto it = ids.find(j.piece);
            if (it == ids.end()) throw LayoutError("unknown piece id '" + j.piece + "'");
            const PlacedPiece& p = layout.pieces().at(it->second);
            checkJointOf(catalog, p.typeId, j.joint);
            return JointRef{it->second, j.joint};
        };
        for (const PieceSpec& p : pieces) {
            if (p.anchor)
                throw LayoutError("piece '" + p.type + "' has an 'anchor', which only maps of the exact track system use");
            if (p.at && p.hasAttach)
                throw LayoutError("piece '" + p.type + "' has both 'at' and 'attach'");
            int index;
            if (p.at) {
                const nlohmann::json& at = *p.at;
                index = layout.placeAt(p.type, at.at(0).get<double>(), at.at(1).get<double>(),
                                       at.at(2).get<double>() * kDegToRad, p.state, p.id);
            } else {
                if (layout.pieces().empty()) throw LayoutError("first piece must use 'at'");
                checkJointOf(catalog, p.type, p.attachJoint);
                std::optional<JointRef> to;
                if (p.to) to = ref(*p.to);
                index = layout.placeAttached(p.type, p.attachJoint, to, p.state, p.id);
            }
            layout.setFlipDriveBox(index, p.flipDriveBox);
            if (!p.id.empty()) ids[p.id] = index;
        }
        for (const ConnectionSpec& c : connections) layout.connect(ref(c.first), ref(c.second));
        return layout;
    }
};

}  // namespace

std::shared_ptr<const Placer> fleischmannPlacer() { return std::make_shared<FleischmannPlacer>(); }

}  // namespace train
