#include "train/gamemap.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <numbers>
#include <unordered_map>

#include "placement.hpp"

namespace train {

namespace {

using nlohmann::json;
constexpr double kDegToRad = std::numbers::pi / 180.0;

int jointIndex(const json& letter) {
    std::string s = letter.get<std::string>();
    if (s.size() != 1 || s[0] < 'A' || s[0] > 'Z') throw LayoutError("bad joint '" + s + "'");
    return s[0] - 'A';
}

// The joint must exist on the piece type; the Layout would only report an index.
int checkedJoint(const Layout& layout, int piece, const json& letter) {
    int joint = jointIndex(letter);
    const PlacedPiece& p = layout.pieces().at(piece);
    if (joint >= static_cast<int>(p.connections.size()))
        throw LayoutError("unknown joint '" + letter.get<std::string>() + "' of '" + p.typeId + "'");
    return joint;
}

TrainSetup loadTrain(const json& train, const Layout& layout,
                     const std::unordered_map<std::string, int>& ids, double bogieSpacing) {
    if (!train.is_object() || !train.contains("start") || !train["start"].is_object())
        throw LayoutError("missing 'train.start'");
    const json& st = train["start"];
    if (!st.contains("piece") || !st["piece"].is_string() || !st.contains("entry") ||
        !st["entry"].is_string())
        throw LayoutError("train.start needs 'piece' and 'entry'");
    if (!st.contains("distance") || !st["distance"].is_number())
        throw LayoutError("train.start needs a numeric 'distance'");
    std::string id = st["piece"].get<std::string>();
    auto it = ids.find(id);
    if (it == ids.end()) throw LayoutError("unknown piece id '" + id + "' in train.start");
    int piece = it->second;
    int entry = checkedJoint(layout, piece, st["entry"]);
    double distance = st["distance"].get<double>();
    TrainSetup setup;
    if (train.contains("speed")) {
        if (!train["speed"].is_number()) throw LayoutError("'train.speed' must be a number");
        setup.speed = train["speed"].get<double>();
    }
    std::string where = "'" + id + "' joint '" + st["entry"].get<std::string>() + "'";
    auto start = enterAt(layout, piece, entry, distance);
    if (!start) {
        int exit = routeOf(layout, piece, entry);
        if (exit == kDeadEnd) throw LayoutError("train.start: piece " + where + " can't be entered");
        auto length = pathLength(layout, piece, entry, exit);
        if (!length) throw LayoutError("train.start: piece " + where + " has no usable route");
        throw LayoutError("train.start distance " + std::to_string(distance) + " is outside [0, " +
                          std::to_string(*length) + "]");
    }
    setup.start = *start;
    if (!rearBogie(layout, setup.start, bogieSpacing))
        throw LayoutError("train.start: the rear bogie would be off the track");
    return setup;
}

}  // namespace

namespace {

LoadResult loadWith(std::string_view text, const TrackSystemOverrides& overrides,
                    double bogieSpacing) {
    LoadResult result;
    try {
        json doc;
        try {
            doc = json::parse(text.begin(), text.end(), nullptr, true, /*ignore_comments=*/true);
        } catch (const json::parse_error& e) {
            throw LayoutError(std::string("invalid JSON: ") + e.what());
        }
        if (!doc.is_object()) throw LayoutError("invalid file: top level must be an object");
        if (!doc.contains("format")) throw LayoutError("missing 'format'");
        if (!doc["format"].is_number_integer() || doc["format"].get<int>() != 1)
            throw LayoutError("unknown format " + doc["format"].dump() + " (expected 1)");
        if (!doc.contains("size")) throw LayoutError("missing 'size'");
        const json& sz = doc["size"];
        if (!sz.is_array() || sz.size() != 2 || !sz[0].is_number() || !sz[1].is_number() ||
            sz[0].get<double>() <= 0 || sz[1].get<double>() <= 0)
            throw LayoutError("malformed 'size': expected [width, height], both positive");
        Vec2 size{sz[0].get<double>(), sz[1].get<double>()};
        // The one place the map's track system is read: it picks the catalogue and the placement.
        if (doc.contains("trackSystem") && !doc["trackSystem"].is_string())
            throw LayoutError("'trackSystem' must be a string");
        TrackSystem sys = trackSystem(doc.value("trackSystem", ""), overrides);
        if (!doc.contains("pieces") || !doc["pieces"].is_array())
            throw LayoutError("missing 'pieces' array");

        std::vector<PieceSpec> pieces;
        std::unordered_map<std::string, int> ids;
        auto jointSpec = [&](const json& j) {
            return JointSpec{j.at("piece").get<std::string>(), jointIndex(j.at("joint"))};
        };
        for (const json& p : doc["pieces"]) {
            PieceSpec spec;
            spec.type = p.at("type").get<std::string>();
            if (!sys.catalog.count(spec.type)) {
                std::string other = systemOfPieceType(spec.type);
                if (!other.empty() && other != sys.name) {
                    std::string id = p.value("id", "");
                    throw LayoutError("piece " + (id.empty() ? std::to_string(pieces.size()) : "'" + id + "'") +
                                      ": type '" + spec.type + "' belongs to the " + other +
                                      " track system, but this map uses the " + sys.name + " system");
                }
                throw LayoutError("unknown piece type '" + spec.type + "'");
            }
            spec.id = p.value("id", "");
            if (!spec.id.empty() && ids.count(spec.id))
                throw LayoutError("duplicate id '" + spec.id + "'");
            // A field of the wrong kind, named with the piece it is on.
            auto badField = [&](const char* key, const char* expected) {
                std::string name = spec.id.empty() ? std::to_string(pieces.size()) : "'" + spec.id + "'";
                return LayoutError(std::string(key) + " " + p[key].dump() + " of piece " + name +
                                   " (" + spec.type + ") is not " + expected);
            };
            if (p.contains("state") && !p["state"].is_number_integer())
                throw badField("state", "an integer");
            if (p.contains("flipDriveBox") && !p["flipDriveBox"].is_boolean())
                throw badField("flipDriveBox", "true or false");
            spec.state = p.value("state", 0);
            spec.flipDriveBox = p.value("flipDriveBox", false);
            if (p.contains("at")) spec.at = p["at"];
            if (p.contains("anchor")) spec.anchor = p["anchor"];
            if (p.contains("attach")) {
                spec.hasAttach = true;
                json attach = p["attach"];
                if (attach.contains("joint")) spec.attachJoint = jointIndex(attach["joint"]);
                if (attach.contains("to")) spec.to = jointSpec(attach["to"]);
            }
            if (!spec.id.empty()) ids[spec.id] = static_cast<int>(pieces.size());
            pieces.push_back(std::move(spec));
        }
        std::vector<ConnectionSpec> connections;
        if (doc.contains("connections"))
            for (const json& c : doc["connections"])
                connections.push_back({jointSpec(c.at(0)), jointSpec(c.at(1))});
        Layout layout = sys.placer->place(sys.catalog, pieces, connections);
        std::optional<TrainSetup> train;
        if (doc.contains("train")) train = loadTrain(doc["train"], layout, ids, bogieSpacing);
        result.map = GameMap{size, std::move(layout), train};
    } catch (const std::exception& e) {
        result.map.reset();
        // Messages quote names from the file, which may hold newlines; keep the error one line.
        result.error = e.what();
        std::replace_if(result.error.begin(), result.error.end(),
                        [](char c) { return c == '\n' || c == '\r'; }, ' ');
    }
    return result;
}

LoadResult loadFile(const std::string& path, const TrackSystemOverrides& overrides,
                    double bogieSpacing) {
    std::ifstream in(path, std::ios::binary);
    std::error_code ec;
    if (!in || std::filesystem::is_directory(path, ec)) {
        LoadResult r;
        r.error = "cannot read file '" + path + "'";
        return r;
    }
    std::stringstream text;
    text << in.rdbuf();
    return loadWith(text.str(), overrides, bogieSpacing);
}

}  // namespace

LoadResult loadGameMap(std::string_view text, double bogieSpacing) {
    return loadWith(text, {}, bogieSpacing);
}
LoadResult loadGameMap(std::string_view text, const Catalog& catalog, double bogieSpacing) {
    return loadWith(text, {catalog, std::nullopt}, bogieSpacing);
}
LoadResult loadGameMap(std::string_view text, const Catalog& catalog, const ExactJointTable& exactJoints,
                       double bogieSpacing) {
    return loadWith(text, {catalog, exactJoints}, bogieSpacing);
}
LoadResult loadGameMapFile(const std::string& path, double bogieSpacing) {
    return loadFile(path, {}, bogieSpacing);
}
LoadResult loadGameMapFile(const std::string& path, const Catalog& catalog, double bogieSpacing) {
    return loadFile(path, {catalog, std::nullopt}, bogieSpacing);
}

}  // namespace train
