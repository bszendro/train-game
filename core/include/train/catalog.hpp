#pragma once
#include "train/piece_type.hpp"

namespace train {

// The built-in Fleischmann Profi H0 catalog: 6101, 6102, 6103, 6120, 6122, 6125, 6127.
// Every curved piece turns left (CCW) from joint A to joint B.
Catalog fleischmannCatalog();

}  // namespace train
