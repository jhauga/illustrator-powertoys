#include "Keep.h"

namespace ipt::layers_panel {

std::string Key(Kind kind, const std::string& name) { return std::string(KindName(kind)) + '\n' + name; }

std::vector<std::pair<std::size_t, std::size_t>> PairCopies(const std::vector<Sibling>& siblings) {
    std::vector<std::pair<std::size_t, std::size_t>> pairs;
    std::vector<bool> taken(siblings.size(), false);
    for (std::size_t i = 0; i < siblings.size(); ++i) {
        if (!siblings[i].copy) continue;
        for (std::size_t j = i + 1; j < siblings.size(); ++j) {
            if (siblings[j].copy || taken[j] || siblings[j].key != siblings[i].key) continue;
            taken[j] = true;
            pairs.emplace_back(i, j);
            break;
        }
    }
    return pairs;
}

std::optional<std::string> TopName(const std::vector<Name>& names) {
    for (const Name& n : names) {
        if (n.own && !n.text.empty()) return n.text;
    }
    return std::nullopt;
}

bool IsPathfinderResult(const SelectionChange& c) {
    if (c.undoing || c.futureNow != 0 || c.pastNow <= c.pastBefore) return false;
    if (!(c.before >= 2 || (c.before == 1 && c.beforeGroup)) || !c.beforeGone) return false;
    if (c.now != 1 || !c.unnamed) return false;
    return c.kind == Kind::Path || c.kind == Kind::Compound || c.kind == Kind::Group;
}

} // namespace ipt::layers_panel
