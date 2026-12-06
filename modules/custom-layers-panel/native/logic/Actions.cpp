#include "Actions.h"

#include <unordered_set>
#include <utility>

namespace ipt::layers_panel {

std::optional<Column> ColumnNamed(const std::string& name) {
    if (name == "visible") return Column::Visible;
    if (name == "locked") return Column::Locked;
    return std::nullopt;
}

bool On(const Node& n, Column column) { return column == Column::Visible ? n.visible : !n.locked; }

Others AltClick(const std::vector<bool>& on, std::size_t clicked) {
    Others out;
    out.offOthers = false;
    for (std::size_t i = 0; i < on.size(); ++i) {
        if (i != clicked && on[i]) out.offOthers = true;
    }
    out.on.assign(on.size(), !out.offOthers);
    if (clicked < on.size()) out.on[clicked] = true;
    return out;
}

std::string Label(Column column, bool on, bool others) {
    std::string verb;
    if (column == Column::Visible) verb = on ? "Show" : "Hide";
    else verb = on ? "Unlock" : "Lock";
    if (others) verb += on ? " All" : " Others";
    return "PowerToys: " + verb;
}

std::string RenameLabel() { return "PowerToys: Rename"; }
std::string PowerRenameLabel() { return "PowerToys: Power Rename"; }

std::optional<std::string> ReadRenames(const Json& items, std::vector<RenameItem>& out) {
    out.clear();
    if (!items.is_array()) return "items is a list.";
    if (items.empty()) return "There is nothing to rename.";
    if (items.size() > kMaxRenames) return "That is too many rows at once.";
    std::unordered_set<int> seen;
    out.reserve(items.size());
    for (const Json& item : items) {
        if (!item.is_object() || !item.contains("id") || !item["id"].is_number_integer() || !item.contains("name") ||
            !item["name"].is_string()) {
            out.clear();
            return "Each item is {id, name}.";
        }
        RenameItem r{ item["id"].get<int>(), item["name"].get<std::string>() };
        if (!seen.insert(r.id).second) {
            out.clear();
            return "A row is named twice.";
        }
        out.push_back(std::move(r));
    }
    return std::nullopt;
}

bool IsPanelCommand(const std::string& name) {
    return name == "copy" || name == "cut" || name == "paste" || name == "selectall";
}

std::optional<std::string> NameProblem(Kind kind, const std::string& name) {
    if (name.size() > kMaxName) return "That name is too long.";
    if (name.find_first_of("\r\n") != std::string::npos) return "A name is one line.";
    if (name.empty() && (kind == Kind::Layer || kind == Kind::Sublayer)) return "A layer needs a name.";
    return std::nullopt;
}

} // namespace ipt::layers_panel
