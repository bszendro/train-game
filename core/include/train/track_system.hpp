#pragma once
// A track system: the catalogue a GameMap's pieces come from and how they are placed. The map's
// own "trackSystem" field picks one, here and nowhere else (see the spec's "Keeping the systems
// apart"): Fleischmann places by pose, with no checks (ADR-0002); the exact system places one
// anchor and checks every connection by exact equality (ADR-0003).
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "train/exact_pose.hpp"
#include "train/piece_type.hpp"

namespace train {

class Placer;  // how a system turns the map's pieces into a Layout (core/src/placement.hpp)

struct TrackSystem {
    std::string name;
    Catalog catalog;
    std::shared_ptr<const Placer> placer;
};

// The system called `name` ("fleischmann", "exact"); an empty name is Fleischmann, so maps
// without the field load as they always did. Throws LayoutError for an unknown name.
// Tests use small systems: `catalog` replaces the system's catalogue, and `exactJoints` the exact
// system's joint table (its placer reads joints from there; Fleischmann has no such table).
struct TrackSystemOverrides {
    std::optional<Catalog> catalog;
    std::optional<ExactJointTable> exactJoints;
};
TrackSystem trackSystem(std::string_view name, const TrackSystemOverrides& overrides = {});

// The name of the system that has a piece type called `typeId`, or "" if none does.
std::string systemOfPieceType(const std::string& typeId);

}  // namespace train
