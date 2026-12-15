#include "train/gamemap.hpp"

#include <nlohmann/json.hpp>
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

}  // namespace

LoadResult loadGameMap(std::string_view text, const Catalog& catalog) {
    LoadResult result;
    try {
        json doc = json::parse(text.begin(), text.end(), nullptr, true, /*ignore_comments=*/true);
        if (doc.at("format").get<int>() != 1) throw LayoutError("unknown format");
        Vec2 size{doc.at("size").at(0).get<double>(), doc.at("size").at(1).get<double>()};

        Layout layout(catalog);
        std::unordered_map<std::string, int> ids;
        auto ref = [&](const json& j) {
            auto it = ids.find(j.at("piece").get<std::string>());
            if (it == ids.end()) throw LayoutError("unknown piece id");
            return JointRef{it->second, jointIndex(j.at("joint"))};
        };

        for (const json& p : doc.at("pieces")) {
            std::string type = p.at("type").get<std::string>();
            std::string id = p.value("id", "");
            int state = p.value("state", 0);
            int index;
            if (p.contains("at")) {
                const json& at = p["at"];
                index = layout.placeAt(type, at.at(0).get<double>(), at.at(1).get<double>(),
                                       at.at(2).get<double>() * kDegToRad, state, id);
            } else {
                json attach = p.value("attach", json::object());
                int joint = attach.contains("joint") ? jointIndex(attach["joint"]) : 0;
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
        result.error = e.what();
    }
    return result;
}

}  // namespace train
