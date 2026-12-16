#pragma once
#include "train/piece_type.hpp"

namespace train {

// The built-in Fleischmann Profi H0 catalog: 6101, 6102, 6103, 6120, 6122, 6125, 6127, the
// curved switches 6174, 6175 and the buffer stop 6116.
// Every curved piece turns left (CCW) from joint A to joint B; so does 6174, and 6175 is its
// mirror image.
Catalog fleischmannCatalog();

}  // namespace train
