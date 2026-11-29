#include "Actions.h"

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

std::optional<std::string> NameProblem(Kind kind, const std::string& name) {
    if (name.size() > kMaxName) return "That name is too long.";
    if (name.find_first_of("\r\n") != std::string::npos) return "A name is one line.";
    if (name.empty() && (kind == Kind::Layer || kind == Kind::Sublayer)) return "A layer needs a name.";
    return std::nullopt;
}

} // namespace ipt::layers_panel
