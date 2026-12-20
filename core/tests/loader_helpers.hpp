#pragma once
// Shared helpers for the loader tests: load a GameMap on the exact test catalog (test_catalog.hpp),
// build a map from its pieces, write an anchor, and check that a load fails with a given message.
#include <catch2/catch_test_macros.hpp>

#include <catch2/matchers/catch_matchers_string.hpp>

#include <string>
#include <vector>

#include "test_catalog.hpp"
#include "train/gamemap.hpp"

namespace train::testing {

inline LoadResult load(const std::string& json, double bogieSpacing = kBogieSpacing) {
    return loadGameMap(json, testExactCatalog(), testExactJoints(), bogieSpacing);
}

// A format-1 map of 1000 x 500 mm with `pieces`, plus `extra` top-level members (each led by a comma).
inline std::string withPieces(const std::string& pieces, const std::string& extra = "") {
    return R"({"format": 1, "size": [1000, 500], "pieces": [)" + pieces + "]" + extra + "}";
}

// An anchor at (x, y) mm, turned `heading` steps of 15 degrees.
inline std::string anchor(int xMm, int yMm, int heading = 0) {
    return R"("anchor": {"at": [[)" + std::to_string(8 * xMm) + R"(, 0, 0, 0], [)" + std::to_string(8 * yMm) +
           R"(, 0, 0, 0]], "heading": )" + std::to_string(heading) + "}";
}

// An anchor at the origin, heading 0.
inline const std::string kOrigin = anchor(0, 0);

// Loading must fail, and the message must name every one of `expected`.
inline void requireLoadError(const LoadResult& r, const std::vector<std::string>& expected) {
    REQUIRE_FALSE(r.ok());
    for (const auto& e : expected) REQUIRE_THAT(r.error, Catch::Matchers::ContainsSubstring(e));
}

inline void requireLoadError(const std::string& json, const std::vector<std::string>& expected) {
    requireLoadError(load(json), expected);
}

}  // namespace train::testing
