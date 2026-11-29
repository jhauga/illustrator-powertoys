#include "Catalog.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <unordered_map>

namespace ipt::command_palette {
namespace {

constexpr std::string_view kPowerToys = "IllustratorPowerToys ";

std::string Trim(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return std::string(s.substr(a, b - a));
}

bool Contains(std::string_view text, std::string_view part) {
    const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
    return std::search(text.begin(), text.end(), part.begin(), part.end(),
                       [&](char a, char b) { return lower(a) == lower(b); }) != text.end();
}

bool EndsWith(std::string_view text, std::string_view end) {
    return text.size() >= end.size() && text.substr(text.size() - end.size()) == end;
}

// "a:b:c" -> "a > b" and "c".
void SplitMenuPath(std::string_view path, std::string& where, std::string& title) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start <= path.size()) {
        const std::size_t colon = path.find(':', start);
        const std::string part = Trim(path.substr(start, colon == std::string_view::npos ? std::string_view::npos : colon - start));
        if (!part.empty()) parts.push_back(part);
        if (colon == std::string_view::npos) break;
        start = colon + 1;
    }
    title = parts.empty() ? std::string() : parts.back();
    where.clear();
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
        if (i) where += " > ";
        where += parts[i];
    }
}

} // namespace

std::vector<NativeEntry> ParseCatalog(const Json& compact) {
    std::vector<NativeEntry> out;
    if (!compact.is_array()) return out;
    std::set<std::string> seen;
    for (const Json& row : compact) {
        if (!row.is_array() || row.size() < 2 || !row[0].is_string() || !row[1].is_string()) continue;
        NativeEntry e;
        e.id = row[0].get<std::string>();
        if (e.id.empty() || !seen.insert(e.id).second) continue;
        SplitMenuPath(row[1].get<std::string>(), e.path, e.title);
        // Help > Debug is Illustrator's own switches, not in its menus.
        if (e.path == "Help > Debug" || e.path.rfind("Help > Debug > ", 0) == 0) continue;
        if (e.title.empty()) e.title = e.id;
        out.push_back(std::move(e));
    }
    return out;
}

ItemText SplitItemText(std::string_view text) {
    ItemText out;
    std::size_t cut = text.find('\b');
    if (cut == std::string_view::npos) cut = text.find('\t');
    const std::string_view label = text.substr(0, cut);
    if (cut != std::string_view::npos) out.shortcut = Trim(text.substr(cut + 1));
    std::string title;
    for (std::size_t i = 0; i < label.size(); ++i) {
        if (label[i] == '&') {
            if (i + 1 < label.size() && label[i + 1] == '&') {
                title += '&';
                ++i;
            }
            continue; // the letter after it is the menu's access key
        }
        title += label[i];
    }
    out.title = Trim(title);
    return out;
}

const char* SourceName(Source source) {
    switch (source) {
    case Source::Native: return "native";
    case Source::PowerToys: return "powertoys";
    case Source::Plugin: return "plugin";
    }
    return "native";
}

std::string GroupPath(std::string_view group) {
    if (group.substr(0, kPowerToys.size()) == kPowerToys) {
        std::string_view rest = group.substr(kPowerToys.size());
        if (rest == "Menu Group") return "Window > PowerToys";
        if (rest == "Copy Color Group") return "Edit > Copy Color";
        if (EndsWith(rest, " Group")) rest.remove_suffix(6);
        for (const auto& [stem, where] : { std::pair<std::string_view, std::string_view>{ "Window ", "Window > PowerToys > " },
                                           { "Copy Color ", "Edit > Copy Color > " },
                                           { "Preferences ", "Edit > Preferences > " } }) {
            if (rest.substr(0, stem.size()) == stem) return std::string(where) + std::string(rest.substr(stem.size()));
        }
        return std::string(rest);
    }
    std::string out;
    for (char c : group) {
        if (c == '/') out += " > ";
        else out += c;
    }
    return Trim(out);
}

bool RunsSomething(const MenuItem& item) {
    if (item.key.empty()) return false;
    const ItemText text = SplitItemText(item.text);
    if (text.title.empty() || text.title == "-") return false;
    if (Contains(item.key, "Separator") || Contains(item.key, "SubMenu")) return false;
    if (item.key.rfind("_GenericPluginMenuItem", 0) == 0) return false;
    return true;
}

std::vector<Command> Merge(const std::vector<NativeEntry>& natives, const std::vector<MenuItem>& items, const MergeOptions& o) {
    std::unordered_map<std::string, const MenuItem*> byKey;
    for (const MenuItem& item : items) byKey.emplace(item.key, &item);

    std::vector<Command> out;
    out.reserve(natives.size() + (o.includePlugins ? items.size() : 0));
    std::set<std::string> nativeIds;
    for (const NativeEntry& n : natives) {
        Command c;
        c.id = n.id;
        c.key = n.id;
        c.title = n.title;
        c.path = n.path;
        if (const auto it = byKey.find(n.id); it != byKey.end()) {
            // The label Illustrator shows now: it follows the language and
            // toggles such as Show and Hide Rulers.
            const ItemText text = SplitItemText(it->second->text);
            if (!text.title.empty()) c.title = text.title;
            c.shortcut = text.shortcut;
            c.enabled = it->second->enabled;
            c.checked = it->second->checked;
            c.hasState = true;
        }
        nativeIds.insert(n.id);
        out.push_back(std::move(c));
    }
    if (!o.includePlugins) return out;

    std::set<std::string> seen;
    for (const MenuItem& item : items) {
        if (nativeIds.count(item.key) || !RunsSomething(item) || !seen.insert(item.key).second) continue;
        Command c;
        const bool ours = item.key.rfind(kPowerToys, 0) == 0;
        if (ours) {
            c.key = item.key.substr(kPowerToys.size());
            if (c.key == o.selfItem || EndsWith(c.key, " Submenu")) continue;
            c.id = "powertoys:" + c.key;
            c.source = Source::PowerToys;
        } else {
            c.key = item.key;
            c.id = "item:" + item.key;
            c.source = Source::Plugin;
        }
        const ItemText text = SplitItemText(item.text);
        c.title = text.title;
        c.shortcut = text.shortcut;
        c.path = GroupPath(item.group);
        c.enabled = item.enabled;
        c.checked = item.checked;
        c.hasState = true;
        out.push_back(std::move(c));
    }
    return out;
}

std::vector<std::string> PushRecent(std::vector<std::string> recents, const std::string& id, std::size_t max) {
    recents.erase(std::remove(recents.begin(), recents.end(), id), recents.end());
    if (max == 0) return {};
    recents.insert(recents.begin(), id);
    if (recents.size() > max) recents.resize(max);
    return recents;
}

} // namespace ipt::command_palette
