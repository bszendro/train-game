#include "train/track_system.hpp"

#include "placement.hpp"
#include "train/catalog.hpp"
#include "train/exact_catalog.hpp"

namespace train {

namespace {
struct Entry {
    const char* name;
    Catalog (*catalog)();
    std::shared_ptr<const Placer> (*placer)();
};
const Entry kSystems[] = {
    {"fleischmann", fleischmannCatalog, fleischmannPlacer},
    {"exact", exactCatalog, exactPlacer},
};
}  // namespace

TrackSystem trackSystem(std::string_view name, std::optional<Catalog> catalog) {
    if (name.empty()) name = "fleischmann";
    for (const Entry& e : kSystems)
        if (name == e.name) return {e.name, catalog ? *catalog : e.catalog(), e.placer()};
    throw LayoutError("unknown track system '" + std::string(name) + "'");
}

std::string systemOfPieceType(const std::string& typeId) {
    for (const Entry& e : kSystems)
        if (e.catalog().count(typeId)) return e.name;
    return "";
}

}  // namespace train
