#include "lib/WindowRules.h"

#include <cstring>

namespace ipt {
namespace {

struct KindName {
    WindowKind kind;
    const char* name;
};
const KindName kKinds[] = {
    { WindowKind::Other, "other" },     { WindowKind::Canvas, "canvas" },       { WindowKind::Dialog, "dialog" },
    { WindowKind::Menu, "menu" },       { WindowKind::Toolbar, "toolbar" },     { WindowKind::CepPanel, "cepPanel" },
    { WindowKind::CepWindow, "cepWindow" }, { WindowKind::Panel, "panel" },     { WindowKind::AppBar, "appBar" },
};

bool AnyIs(const char* const* chain, std::size_t count, const std::string& cls) {
    for (std::size_t i = 0; i < count; ++i) {
        if (chain[i] && cls == chain[i]) return true;
    }
    return false;
}

} // namespace

const char* WindowKindName(WindowKind kind) {
    for (const auto& k : kKinds) {
        if (k.kind == kind) return k.name;
    }
    return "other";
}

WindowKind KindFromName(std::string_view name) {
    for (const auto& k : kKinds) {
        if (name == k.name) return k.kind;
    }
    return WindowKind::Other;
}

WindowRules WindowRules::Parse(const Json& file, std::string_view system, std::vector<std::string>* problems) {
    WindowRules out;
    const auto section = file.find(std::string(system));
    if (section == file.end() || !section->is_object()) {
        if (problems) problems->push_back("no \"" + std::string(system) + "\" section");
        return out;
    }
    const auto rules = section->find("rules");
    if (rules == section->end() || !rules->is_array()) return out;
    for (const auto& r : *rules) {
        if (!r.is_object()) continue;
        const std::string kindName = r.value("kind", std::string());
        Rule rule;
        rule.kind = KindFromName(kindName);
        rule.selfClass = r.value("class", std::string());
        rule.ancestorClass = r.value("ancestorClass", std::string());
        rule.alsoAncestorClass = r.value("andAncestorClass", std::string());
        if (rule.kind == WindowKind::Other && kindName != "other") {
            if (problems) problems->push_back("unknown kind \"" + kindName + "\"");
            continue;
        }
        if (rule.selfClass.empty() && rule.ancestorClass.empty()) {
            if (problems) problems->push_back("a \"" + kindName + "\" rule names no class");
            continue;
        }
        out.rules_.push_back(std::move(rule));
    }
    return out;
}

WindowKind WindowRules::Classify(const char* const* chain, std::size_t count) const {
    if (!chain || count == 0) return WindowKind::Other;
    for (const Rule& rule : rules_) {
        if (!rule.selfClass.empty() && (!chain[0] || rule.selfClass != chain[0])) continue;
        if (!rule.ancestorClass.empty() && !AnyIs(chain, count, rule.ancestorClass)) continue;
        if (!rule.alsoAncestorClass.empty() && !AnyIs(chain, count, rule.alsoAncestorClass)) continue;
        return rule.kind;
    }
    return WindowKind::Other;
}

WindowKind WindowRules::Classify(const std::vector<std::string>& chain) const {
    std::vector<const char*> raw;
    for (const auto& c : chain) raw.push_back(c.c_str());
    return Classify(raw.data(), raw.size());
}

} // namespace ipt
