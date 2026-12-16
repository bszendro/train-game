#include "train/layout.hpp"

#include <cmath>
#include <numbers>

namespace train {

Vec2 toWorld(const PlacedPiece& piece, Vec2 local) {
    const double c = std::cos(piece.angle), s = std::sin(piece.angle);
    return {piece.pos.x + c * local.x - s * local.y, piece.pos.y + s * local.x + c * local.y};
}

Path toWorld(const PlacedPiece& piece, Path local) {
    for (Segment& g : local.segments) {
        if (g.kind == Segment::Kind::Arc) {
            g.centre = toWorld(piece, g.centre);
            g.startAngle += piece.angle;
        } else {
            g.from = toWorld(piece, g.from);
            g.to = toWorld(piece, g.to);
        }
    }
    return local;
}

const PieceType& Layout::typeNamed(const std::string& typeId) const {
    auto it = catalog_.find(typeId);
    if (it == catalog_.end()) throw LayoutError("unknown piece type '" + typeId + "'");
    return it->second;
}

void Layout::checkJoint(JointRef j) const {
    if (j.piece < 0 || j.piece >= static_cast<int>(pieces_.size()))
        throw LayoutError("unknown piece index " + std::to_string(j.piece));
    if (j.joint < 0 || j.joint >= static_cast<int>(pieces_[j.piece].connections.size()))
        throw LayoutError("unknown joint index " + std::to_string(j.joint));
}

JointPose Layout::jointPose(JointRef j) const {
    checkJoint(j);
    const PlacedPiece& p = pieces_[j.piece];
    const Joint& lj = typeOf(j.piece).joints[j.joint];
    return {toWorld(p, lj.pos), p.angle + lj.angle};
}

int Layout::placeAt(const std::string& typeId, double x, double y, double angle, int state,
                    std::string id) {
    return place(typeId, x, y, angle, state, std::move(id), true);
}

int Layout::place(const std::string& typeId, double x, double y, double angle, int state,
                  std::string id, bool placedAtPose) {
    const PieceType& t = typeNamed(typeId);
    if (state < 0 || state >= static_cast<int>(t.states.size())) {
        std::string name = id.empty() ? std::to_string(pieces_.size()) : "'" + id + "'";
        throw LayoutError("unknown state " + std::to_string(state) + " of piece " + name + " (" +
                          typeId + ")");
    }
    PlacedPiece p;
    p.id = std::move(id);
    p.typeId = typeId;
    p.pos = {x, y};
    p.angle = angle;
    p.state = state;
    p.placedAt = placedAtPose;
    p.connections.assign(t.joints.size(), std::nullopt);
    pieces_.push_back(std::move(p));
    return static_cast<int>(pieces_.size()) - 1;
}

int Layout::placeAttached(const std::string& typeId, int joint, std::optional<JointRef> to,
                          int state, std::string id) {
    const PieceType& t = typeNamed(typeId);
    if (joint < 0 || joint >= static_cast<int>(t.joints.size()))
        throw LayoutError("unknown joint index " + std::to_string(joint) + " of '" + typeId + "'");
    if (!to) {
        if (pieces_.empty()) throw LayoutError("attach without a target: no previous piece");
        const auto& slots = pieces_.back().connections;
        for (int i = pieces_.back().placedAt ? 1 : 0; i < static_cast<int>(slots.size()); ++i) {
            if (!slots[i]) {
                to = JointRef{static_cast<int>(pieces_.size()) - 1, i};
                break;
            }
        }
        if (!to) throw LayoutError("attach without a target: previous piece has no free joint");
    }
    JointPose target = jointPose(*to);
    if (pieces_[to->piece].connections[to->joint])
        throw LayoutError("target joint is already connected");
    const Joint& mine = t.joints[joint];
    double angle = target.angle + std::numbers::pi - mine.angle;
    double c = std::cos(angle), s = std::sin(angle);
    double x = target.pos.x - (c * mine.pos.x - s * mine.pos.y);
    double y = target.pos.y - (s * mine.pos.x + c * mine.pos.y);
    int index = place(typeId, x, y, angle, state, std::move(id), false);
    connect({index, joint}, *to);
    return index;
}

void Layout::connect(JointRef a, JointRef b) {
    checkJoint(a);
    checkJoint(b);
    if (pieces_[a.piece].connections[a.joint] || pieces_[b.piece].connections[b.joint] || a == b)
        throw LayoutError("joint connected twice");
    pieces_[a.piece].connections[a.joint] = b;
    pieces_[b.piece].connections[b.joint] = a;
}

std::string describeSwitches(const Layout& layout) {
    std::string out;
    const auto& pieces = layout.pieces();
    for (int i = 0; i < static_cast<int>(pieces.size()); ++i) {
        if (layout.typeOf(i).states.size() < 2) continue;
        const PieceType& type = layout.typeOf(i);
        const int state = pieces[i].state;
        const std::string& stateName = type.states.at(state).name;
        const std::string name =
            stateName.empty() ? std::string(1, static_cast<char>('A' + branchOf(type, state)))
                              : stateName;
        out += "switch_" + (pieces[i].id.empty() ? std::to_string(i) : pieces[i].id) + "=" + name +
               "\n";
    }
    return out;
}

}  // namespace train
