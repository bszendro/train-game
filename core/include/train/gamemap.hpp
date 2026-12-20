#pragma once
// A GameMap: size and layout. Loaded from JSON (comments allowed).
#include <string>
#include <string_view>

#include "train/exact_pose.hpp"
#include "train/layout.hpp"
#include "train/locomotive.hpp"
#include "train/piece_type.hpp"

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

// Pieces come from the exact catalog (exact_catalog.hpp). The first piece has
// "anchor": {"at": [[a,b,c,d],[a,b,c,d]], "heading": k} (eighths of a mm; k in 0..23, steps of
// 15 degrees), every other piece "attach": {"joint": .., "to": {"piece": .., "joint": ..}}
// (defaults: joint A, on the previous piece's first free joint, past the anchor's A), and every
// connection is checked exactly (ADR-0003).
// `train.start` {piece, entry, distance} must put both bogies
// on the track; `bogieSpacing` is the distance the rear bogie sits behind the front one.
LoadResult loadGameMap(std::string_view json, double bogieSpacing = kBogieSpacing);
// As above, with `catalog` and its exact joints `exactJoints` in place of the exact catalog
// (tests use small catalogs).
LoadResult loadGameMap(std::string_view json, const Catalog& catalog, const ExactJointTable& exactJoints,
                       double bogieSpacing = kBogieSpacing);

// Reads the file and loads it; an unreadable file is a load error too.
LoadResult loadGameMapFile(const std::string& path, double bogieSpacing = kBogieSpacing);
LoadResult loadGameMapFile(const std::string& path, const Catalog& catalog, const ExactJointTable& exactJoints,
                           double bogieSpacing = kBogieSpacing);

}  // namespace train
