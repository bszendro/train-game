#include "train/track_system.hpp"

#include <map>

#include "placement.hpp"
#include "train/catalog.hpp"
#include "train/exact_catalog.hpp"

namespace train {

namespace {
struct Entry {
    const char* name;
    Catalog (*catalog)();
    std::shared_ptr<const Placer> (*placer)(const TrackSystemOverrides&);
};
const Entry kSystems[] = {
    {"fleischmann", fleischmannCatalog, [](const TrackSystemOverrides&) { return fleischmannPlacer(); }},
    {"exact", exactCatalog,
     [](const TrackSystemOverrides& o) { return exactPlacer(o.exactJoints ? *o.exactJoints : exactJoints()); }},
};
}  // namespace

TrackSystem trackSystem(std::string_view name, const TrackSystemOverrides& overrides) {
    if (name.empty()) name = "fleischmann";
    for (const Entry& e : kSystems)
        if (name == e.name)
            return {e.name, overrides.catalog ? *overrides.catalog : e.catalog(), e.placer(overrides)};
    throw LayoutError("unknown track system '" + std::string(name) + "'");
}

std::string systemOfPieceType(const std::string& typeId) {
    // Built once: piece type -> system, first system listed wins.
    static const std::map<std::string, std::string> owner = [] {
        std::map<std::string, std::string> m;
        for (const Entry& e : kSystems)
            for (const auto& [id, type] : e.catalog()) m.emplace(id, e.name);
        return m;
    }();
    auto it = owner.find(typeId);
    return it == owner.end() ? "" : it->second;
}

}  // namespace train
