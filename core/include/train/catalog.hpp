#pragma once
#include "train/piece_type.hpp"

namespace train {

// The built-in Fleischmann Profi H0 catalog: 6101, 6102, 6103, 6114, 6120, 6122, 6125, 6127,
// 6138, the curved switches 6174, 6175, the standard switches 6170, 6171,
// the three-way switch 6157, the double slip 6164 and the buffer stop 6116.
// Every curved piece turns left (CCW) from joint A to joint B; so do 6170 and 6174, and 6171 and
// 6175 are their mirror images.
Catalog fleischmannCatalog();

}  // namespace train
