#pragma once
// A GameMap: size and layout. Loaded from JSON (comments allowed).
#include <string>
#include <string_view>

#include "train/layout.hpp"
#include "train/locomotive.hpp"

namespace train {

// The locomotive's start: front bogie position and the (temporary) signed speed in mm/s.
struct TrainSetup {
    BogiePos start;
    double speed = 0;
};

struct GameMap {
    Vec2 size;  // spans x in [0, w], y in [0, h]; only bounds the camera
    Layout layout;
    std::optional<TrainSetup> train;  // absent: no locomotive
};

struct LoadResult {
    std::optional<GameMap> map;
    std::string error;  // set when map is empty
    bool ok() const { return map.has_value(); }
};

// Angles in the file are degrees. `train.start` {piece, entry, distance} must put both bogies
// on the track; `bogieSpacing` is the distance the rear bogie sits behind the front one.
LoadResult loadGameMap(std::string_view json, const Catalog& catalog,
                       double bogieSpacing = kBogieSpacing);

// Reads the file and loads it; an unreadable file is a load error too.
LoadResult loadGameMapFile(const std::string& path, const Catalog& catalog,
                           double bogieSpacing = kBogieSpacing);

}  // namespace train
