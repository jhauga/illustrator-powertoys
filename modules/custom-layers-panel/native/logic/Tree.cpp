#include "Tree.h"

#include <algorithm>
#include <cstdio>

namespace ipt::layers_panel {

const char* KindName(Kind kind) {
    switch (kind) {
    case Kind::Layer: return "layer";
    case Kind::Sublayer: return "sublayer";
    case Kind::Group: return "group";
    case Kind::ClipGroup: return "clipGroup";
    case Kind::Compound: return "compound";
    case Kind::Path: return "path";
    case Kind::Text: return "text";
    case Kind::Placed: return "placed";
    case Kind::Raster: return "raster";
    case Kind::Symbol: return "symbol";
    case Kind::Mesh: return "mesh";
    case Kind::Plugin: return "plugin";
    case Kind::Other: return "other";
    }
    return "other";
}

const char* DefaultName(Kind kind) {
    switch (kind) {
    case Kind::Layer:
    case Kind::Sublayer: return "<Layer>";
    case Kind::Group: return "<Group>";
    case Kind::ClipGroup: return "<Clip Group>";
    case Kind::Compound: return "<Compound Path>";
    case Kind::Path: return "<Path>";
    case Kind::Text: return "<Text>";
    case Kind::Placed: return "<Linked File>";
    case Kind::Raster: return "<Image>";
    case Kind::Symbol: return "<Symbol>";
    case Kind::Mesh: return "<Mesh>";
    case Kind::Plugin: return "<Plug-in Object>";
    case Kind::Other: return "<Object>";
    }
    return "<Object>";
}

bool Opens(Kind kind) {
    return kind == Kind::Layer || kind == Kind::Sublayer || kind == Kind::Group || kind == Kind::ClipGroup;
}

bool Node::operator==(const Node& o) const {
    return id == o.id && parent == o.parent && kind == o.kind && name == o.name && depth == o.depth && visible == o.visible &&
           locked == o.locked && templ == o.templ && printable == o.printable && clip == o.clip && layerColor == o.layerColor &&
           decorative == o.decorative && unnamed == o.unnamed && childCount == o.childCount;
}

Json ToJson(const Node& n) {
    Json j{ { "id", n.id },       { "parent", n.parent },   { "kind", KindName(n.kind) }, { "name", n.name },
            { "depth", n.depth }, { "visible", n.visible }, { "locked", n.locked },       { "childCount", n.childCount } };
    // The rarer fields only when they say something.
    if (n.templ) j["template"] = true;
    if (!n.printable) j["printable"] = false;
    if (n.clip) j["clip"] = true;
    if (n.decorative) j["decorative"] = true;
    if (n.unnamed) j["unnamed"] = true;
    if (!n.layerColor.empty()) j["layerColor"] = n.layerColor;
    return j;
}

std::string Hex(std::uint16_t red, std::uint16_t green, std::uint16_t blue) {
    char text[8];
    std::snprintf(text, sizeof text, "#%02X%02X%02X", red >> 8, green >> 8, blue >> 8);
    return text;
}

Delta Diff(const Snapshot& before, const Snapshot& after) {
    Delta d;
    for (const auto& [id, node] : after.nodes) {
        const auto it = before.nodes.find(id);
        if (it == before.nodes.end() || it->second != node) d.upsert.push_back(node);
    }
    for (const auto& [id, node] : before.nodes) {
        if (!after.nodes.count(id)) d.remove.push_back(id);
    }
    for (const auto& [parent, ids] : after.children) {
        const auto list = before.children.find(parent);
        const auto total = before.totals.find(parent);
        const auto now = after.totals.find(parent);
        const int nowTotal = now == after.totals.end() ? static_cast<int>(ids.size()) : now->second;
        if (list == before.children.end() || list->second != ids || total == before.totals.end() || total->second != nowTotal) {
            d.lists.push_back(parent);
        }
    }
    // In a stable order, so the same change makes the same message.
    std::sort(d.upsert.begin(), d.upsert.end(), [](const Node& a, const Node& b) { return a.id < b.id; });
    std::sort(d.remove.begin(), d.remove.end());
    // A delta that touches most rows is worse than sending them again.
    const std::size_t changes = d.upsert.size() + d.remove.size();
    d.reset = changes > 50 && changes > after.nodes.size() / 2;
    return d;
}

Json DeltaJson(const Delta& d, const Snapshot& after, int version) {
    Json upsert = Json::array();
    for (const Node& n : d.upsert) upsert.push_back(ToJson(n));
    Json lists = Json::array();
    for (const int parent : d.lists) {
        const auto ids = after.children.find(parent);
        const auto total = after.totals.find(parent);
        lists.push_back({ { "parent", parent },
                          { "ids", ids == after.children.end() ? Json::array() : Json(ids->second) },
                          { "total", total == after.totals.end() ? 0 : total->second } });
    }
    return Json{ { "version", version }, { "upsert", upsert }, { "remove", d.remove }, { "lists", lists } };
}

Json PageJson(const Snapshot& s, int parent, int offset) {
    Json nodes = Json::array();
    const auto ids = s.children.find(parent);
    if (ids != s.children.end()) {
        for (std::size_t i = static_cast<std::size_t>(std::max(offset, 0)); i < ids->second.size(); ++i) {
            const auto node = s.nodes.find(ids->second[i]);
            if (node != s.nodes.end()) nodes.push_back(ToJson(node->second));
        }
    }
    const auto total = s.totals.find(parent);
    return Json{ { "parent", parent },
                 { "offset", offset },
                 { "total", total == s.totals.end() ? 0 : total->second },
                 { "nodes", nodes } };
}

} // namespace ipt::layers_panel
