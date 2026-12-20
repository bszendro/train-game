#pragma once
// Internal to the core library: a map's pieces as the loader reads them, and the Placer each
// track system supplies to turn them into a Layout.
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "train/exact_pose.hpp"
#include "train/layout.hpp"

namespace train {

struct JointSpec {
    std::string piece;  // an id
    int joint = 0;
};

struct PieceSpec {
    std::string type;
    std::string id;  // may be empty
    int state = 0;
    bool flipDriveBox = false;
    std::optional<nlohmann::json> at;      // [x, y, degrees]: Fleischmann
    std::optional<nlohmann::json> anchor;  // {"at": ..., "heading": k}: exact
    bool hasAttach = false;
    int attachJoint = 0;            // my joint
    // Absent: the previous piece's first free joint (past A, if that piece has a pose or is the anchor).
    std::optional<JointSpec> to;
};

using ConnectionSpec = std::pair<JointSpec, JointSpec>;

class Placer {
public:
    virtual ~Placer() = default;
    // Builds the layout, with every connection (attached and declared) made.
    virtual Layout place(const Catalog& catalog, const std::vector<PieceSpec>& pieces,
                         const std::vector<ConnectionSpec>& connections) const = 0;
};

std::shared_ptr<const Placer> fleischmannPlacer();
// `joints`: every piece type's exact joints (the real table, or a small one in tests).
std::shared_ptr<const Placer> exactPlacer(ExactJointTable joints);

// "unknown joint 'Z' of 'S100'" unless the type has that joint.
inline void checkJointOf(const Catalog& catalog, const std::string& typeId, int joint) {
    if (joint >= static_cast<int>(catalog.at(typeId).joints.size()))
        throw LayoutError(std::string("unknown joint '") + static_cast<char>('A' + joint) +
                          "' of '" + typeId + "'");
}

}  // namespace train
