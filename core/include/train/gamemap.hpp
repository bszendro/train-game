#pragma once
// A GameMap: size and layout. Loaded from JSON (comments allowed).
#include <string>
#include <string_view>

#include "train/layout.hpp"

namespace train {

struct GameMap {
    Vec2 size;  // spans x in [0, w], y in [0, h]; only bounds the camera
    Layout layout;
};

struct LoadResult {
    std::optional<GameMap> map;
    std::string error;  // set when map is empty
    bool ok() const { return map.has_value(); }
};

// The `train` object is accepted and ignored for now. Angles in the file are degrees.
LoadResult loadGameMap(std::string_view json, const Catalog& catalog);

// Reads the file and loads it; an unreadable file is a load error too.
LoadResult loadGameMapFile(const std::string& path, const Catalog& catalog);

}  // namespace train
