#pragma once
// Layout: placed pieces with absolute pose, state and one connection slot per joint.
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "train/piece_type.hpp"

namespace train {

struct JointRef {
    int piece = 0;  // index into Layout::pieces()
    int joint = 0;  // index into the piece type's joints
    bool operator==(const JointRef&) const = default;
};

struct PlacedPiece {
    std::string id;  // may be empty
    std::string typeId;
    Vec2 pos;
    double angle = 0;  // radians; local +x axis
    int state = 0;
    bool placedAt = false;  // placed by pose: its joint A is not a default attach target
    bool flipDriveBox = false;  // its drive boxes are mirrored to the other side of the track
    std::vector<std::optional<JointRef>> connections;  // one slot per joint
};

// A point, or a whole path, of the piece's local frame in world coordinates.
Vec2 toWorld(const PlacedPiece& piece, Vec2 local);
Path toWorld(const PlacedPiece& piece, Path local);

struct JointPose {
    Vec2 pos;
    double angle;  // outward direction, world
};

struct LayoutError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

class Layout {
public:
    explicit Layout(Catalog catalog) : catalog_(std::move(catalog)) {}

    // Joint A at (x, y), local +x axis at `angle`. Returns the new piece's index.
    int placeAt(const std::string& typeId, double x, double y, double angle, int state = 0,
                std::string id = "");
    // My `joint` touches `to` with opposite heading and the connection is made both ways.
    // Default `to`: the first free joint (letter order) of the previous piece; a piece placed
    // with placeAt doesn't offer its joint A, so a chain continues forward from the first piece.
    int placeAttached(const std::string& typeId, int joint = 0,
                      std::optional<JointRef> to = std::nullopt, int state = 0,
                      std::string id = "");
    // Mutual connection; throws LayoutError if a joint is unknown or already connected.
    void connect(JointRef a, JointRef b);
    // `state` must be one of the piece type's states.
    void setState(int piece, int state) { pieces_.at(piece).state = state; }
    void setFlipDriveBox(int piece, bool flip) { pieces_.at(piece).flipDriveBox = flip; }

    const std::vector<PlacedPiece>& pieces() const { return pieces_; }
    const PieceType& typeOf(int piece) const { return catalog_.at(pieces_.at(piece).typeId); }
    JointPose jointPose(JointRef j) const;

private:
    int place(const std::string& typeId, double x, double y, double angle, int state,
              std::string id, bool placedAtPose);
    const PieceType& typeNamed(const std::string& typeId) const;
    void checkJoint(JointRef j) const;

    Catalog catalog_;
    std::vector<PlacedPiece> pieces_;
};

// The switches' state dump lines: switch_<id>=<state>, one per placed piece with more than one
// state, each ending in '\n'. <state> is the piece type's name for the state, or else the joint its
// root (A) currently leads to; <id> is the piece's id, or its index when it has none.
std::string describeSwitches(const Layout& layout);

}  // namespace train
