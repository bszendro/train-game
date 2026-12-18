#pragma once
// The exact track system's catalogue: G250, R1-30, R1-15, R2-30, R2-15, GK15L/R, W15L/R, DW15,
// DKW15, X15, BW30L/R and P. Kept apart from Fleischmann's catalogue (catalog.hpp): the joints
// are exact numbers (exactJoints), and exactCatalog() derives ordinary double-geometry
// PieceTypes from them. See .scratch/exact-track-system/spec.md.
#include <map>
#include <string>
#include <vector>

#include "train/exact_pose.hpp"
#include "train/piece_type.hpp"

namespace train {

// A piece's body (its ballast bed) is this wide, the same for every piece of the system, mm.
inline constexpr double kExactBodyWidth = 32.8;

// Each piece type's exact joints, in the order of PieceType::joints (A first).
using ExactJointTable = std::map<std::string, std::vector<ExactPose>>;
const ExactJointTable& exactJoints();

// The exact system's piece types: ordinary PieceTypes whose geometry (joints and fitted paths) is
// in double, derived from exactJoints().
Catalog exactCatalog();

}  // namespace train
