#include "train/gamemap.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <numbers>
#include <unordered_map>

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

}  // namespace

LoadResult loadGameMap(std::string_view text, const Catalog& catalog) {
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
        if (!doc.contains("pieces") || !doc["pieces"].is_array())
            throw LayoutError("missing 'pieces' array");

        Layout layout(catalog);
        std::unordered_map<std::string, int> ids;
        auto ref = [&](const json& j) {
            std::string id = j.at("piece").get<std::string>();
            auto it = ids.find(id);
            if (it == ids.end()) throw LayoutError("unknown piece id '" + id + "'");
            return JointRef{it->second, checkedJoint(layout, it->second, j.at("joint"))};
        };

        for (const json& p : doc["pieces"]) {
            std::string type = p.at("type").get<std::string>();
            if (!catalog.count(type)) throw LayoutError("unknown piece type '" + type + "'");
            std::string id = p.value("id", "");
            if (!id.empty() && ids.count(id)) throw LayoutError("duplicate id '" + id + "'");
            int state = p.value("state", 0);
            if (p.contains("at") && p.contains("attach"))
                throw LayoutError("piece '" + type + "' has both 'at' and 'attach'");
            int index;
            if (p.contains("at")) {
                const json& at = p["at"];
                index = layout.placeAt(type, at.at(0).get<double>(), at.at(1).get<double>(),
                                       at.at(2).get<double>() * kDegToRad, state, id);
            } else {
                if (layout.pieces().empty()) throw LayoutError("first piece must use 'at'");
                json attach = p.value("attach", json::object());
                int joint = 0;
                if (attach.contains("joint")) {
                    joint = jointIndex(attach["joint"]);
                    if (joint >= static_cast<int>(catalog.at(type).joints.size()))
                        throw LayoutError("unknown joint '" + attach["joint"].get<std::string>() +
                                          "' of '" + type + "'");
                }
                std::optional<JointRef> to;
                if (attach.contains("to")) to = ref(attach["to"]);
                index = layout.placeAttached(type, joint, to, state, id);
            }
            if (!id.empty()) ids[id] = index;
        }
        if (doc.contains("connections")) {
            for (const json& c : doc["connections"]) layout.connect(ref(c.at(0)), ref(c.at(1)));
        }
        result.map = GameMap{size, std::move(layout)};
    } catch (const std::exception& e) {
        result.map.reset();
        // Messages quote names from the file, which may hold newlines; keep the error one line.
        result.error = e.what();
        std::replace_if(result.error.begin(), result.error.end(),
                        [](char c) { return c == '\n' || c == '\r'; }, ' ');
    }
    return result;
}

LoadResult loadGameMapFile(const std::string& path, const Catalog& catalog) {
    std::ifstream in(path, std::ios::binary);
    std::error_code ec;
    if (!in || std::filesystem::is_directory(path, ec)) {
        LoadResult r;
        r.error = "cannot read file '" + path + "'";
        return r;
    }
    std::stringstream text;
    text << in.rdbuf();
    return loadGameMap(text.str(), catalog);
}

}  // namespace train
