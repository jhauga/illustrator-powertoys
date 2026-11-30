#include "Guard.h"

#include <algorithm>
#include <cctype>
#include <regex>

namespace ipt::swatch_guard {
namespace {

char Lower(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

bool SameName(std::string_view a, std::string_view b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return Lower(x) == Lower(y); });
}

bool InList(const std::vector<std::string>& list, std::string_view name) {
    return std::any_of(list.begin(), list.end(), [&](const std::string& item) { return SameName(item, name); });
}

bool Allowlisted(const Swatch& s, const Options& o) {
    return std::any_of(o.allowlist.begin(), o.allowlist.end(), [&](const std::string& p) { return GlobMatch(p, s.name); });
}

// Kept whatever came before: the person's own lists, and what is already
// in quarantine.
bool AlwaysKept(const Swatch& s, const Options& o, Reason* reason) {
    if (Allowlisted(s, o)) {
        *reason = Reason::Allowlisted;
        return true;
    }
    if (!s.group.empty() && InList(o.protectedGroups, s.group)) {
        *reason = Reason::ProtectedGroup;
        return true;
    }
    if (!s.group.empty() && SameName(s.group, o.quarantineGroup)) {
        *reason = Reason::InQuarantine;
        return true;
    }
    if (s.kind == Kind::Other) {
        *reason = Reason::NotPaint;
        return true;
    }
    return false;
}

} // namespace

Kind KindFrom(std::string_view kind, bool spot) {
    if (kind == "rgb" || kind == "cmyk" || kind == "gray") return Kind::Process;
    if (kind == "custom") return spot ? Kind::Spot : Kind::Global;
    if (kind == "gradient") return Kind::Gradient;
    if (kind == "pattern") return Kind::Pattern;
    return Kind::Other;
}

const char* KindName(Kind kind) {
    switch (kind) {
    case Kind::Process: return "process";
    case Kind::Global: return "global";
    case Kind::Spot: return "spot";
    case Kind::Gradient: return "gradient";
    case Kind::Pattern: return "pattern";
    case Kind::Other: return "other";
    }
    return "other";
}

std::string Identity(const Swatch& s) {
    return s.name + '\x1f' + KindName(s.kind) + '\x1f' + s.definition;
}

std::string LibraryKey(const Swatch& s) {
    return s.name + '\x1f' + KindName(s.kind);
}

Options OptionsFrom(const Json& v) {
    Options o;
    if (!v.is_object()) return o;
    const auto flag = [&](const char* key, bool fallback) {
        const auto it = v.find(key);
        return it != v.end() && it->is_boolean() ? it->get<bool>() : fallback;
    };
    const auto list = [&](const char* key) {
        std::vector<std::string> out;
        if (const auto it = v.find(key); it != v.end() && it->is_array()) {
            for (const auto& item : *it) {
                if (item.is_string() && !item.get<std::string>().empty()) out.push_back(item.get<std::string>());
            }
        }
        return out;
    };
    o.guardColors = flag("guardColors", o.guardColors);
    o.guardGradients = flag("guardGradients", o.guardGradients);
    o.guardPatterns = flag("guardPatterns", o.guardPatterns);
    o.guardSpotColors = flag("guardSpotColors", o.guardSpotColors);
    if (const auto it = v.find("action"); it != v.end() && it->is_string()) {
        o.action = it->get<std::string>() == "remove" ? Action::Remove : Action::Quarantine;
    }
    if (const auto it = v.find("quarantineGroup"); it != v.end() && it->is_string() && !it->get<std::string>().empty()) {
        o.quarantineGroup = it->get<std::string>();
    }
    o.allowlist = list("allowlist");
    o.protectedGroups = list("protectedGroups");
    if (const auto it = v.find("originWindowMs"); it != v.end() && it->is_number_integer()) {
        o.originWindowMs = std::clamp(it->get<int>(), 100, 10000);
    }
    return o;
}

bool GlobMatch(std::string_view pattern, std::string_view text) {
    // The classic two-pointer walk, going back to the last star on a miss.
    std::size_t p = 0, t = 0, star = std::string_view::npos, mark = 0;
    while (t < text.size()) {
        if (p < pattern.size() && (pattern[p] == '?' || Lower(pattern[p]) == Lower(text[t]))) {
            ++p;
            ++t;
        } else if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            mark = t;
        } else if (star != std::string_view::npos) {
            p = star + 1;
            t = ++mark;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') ++p;
    return p == pattern.size();
}

const char* ReasonName(Reason reason) {
    switch (reason) {
    case Reason::Allowlisted: return "allowlisted";
    case Reason::ProtectedGroup: return "protectedGroup";
    case Reason::InQuarantine: return "inQuarantine";
    case Reason::NotPaint: return "notPaint";
    case Reason::NoPanelClick: return "noPanelClick";
    case Reason::NotInLibrary: return "notInLibrary";
    case Reason::TooLate: return "tooLate";
    case Reason::CommandBetween: return "commandBetween";
    case Reason::NothingSelected: return "nothingSelected";
    case Reason::NotPainted: return "notPainted";
    case Reason::Library: return "library";
    case Reason::SwatchLibrary: return "swatchLibrary";
    }
    return "noPanelClick";
}

Decision Classify(const Swatch& s, const Signals& signals, double changeAt, const Paint& selection, const Options& o) {
    Decision d;
    if (AlwaysKept(s, o, &d.reason)) return d;
    // Every HTML panel counts but PowerToys' own, whose clicks the module
    // records as Other (the Custom Layers Panel tells the core about them);
    // the Libraries panel cannot be told from another extension's (S1).
    const bool html = signals.hasPointer && signals.pointerWindow == WindowKind::CepPanel;
    // Native panels all look alike (S1), so a swatch library's panel is told
    // apart by what it holds: a swatch of the new one's name and kind.
    const bool native = signals.hasPointer && signals.pointerWindow == WindowKind::Panel;
    if (!html && !native) {
        d.reason = Reason::NoPanelClick;
        return d;
    }
    const double ago = changeAt - signals.pointerAt;
    if (ago < 0 || ago * 1000.0 > o.originWindowMs) {
        d.reason = Reason::TooLate;
        return d;
    }
    if (signals.lastCommandAt >= signals.pointerAt && signals.lastCommandAt <= changeAt) {
        d.reason = Reason::CommandBetween;
        return d;
    }
    // After the timing: the module reads the open libraries only for a
    // click in time.
    if (native && !signals.openLibrarySwatches.count(LibraryKey(s))) {
        d.reason = Reason::NotInLibrary;
        return d;
    }
    // A swatch library's click with nothing selected adds no swatch; one
    // that comes then was dragged into the Swatches panel (S4, step 16).
    if (native && !selection.selected) {
        d.reason = Reason::NothingSelected;
        return d;
    }
    if (s.definition != selection.fill && s.definition != selection.stroke) {
        d.reason = Reason::NotPainted;
        return d;
    }
    d.library = true;
    d.reason = html ? Reason::Library : Reason::SwatchLibrary;
    return d;
}

bool Guarded(Kind kind, const Options& o) {
    switch (kind) {
    case Kind::Process:
    case Kind::Global: return o.guardColors;
    case Kind::Spot: return o.guardSpotColors;
    case Kind::Gradient: return o.guardGradients;
    case Kind::Pattern: return o.guardPatterns;
    case Kind::Other: return false;
    }
    return false;
}

const char* StepName(Step step) {
    switch (step) {
    case Step::Keep: return "keep";
    case Step::Quarantine: return "quarantine";
    case Step::Remove: return "remove";
    }
    return "keep";
}

Step StepFor(const Swatch& s, const Decision& d, const Options& o) {
    if (!d.library || !Guarded(s.kind, o)) return Step::Keep;
    return o.action == Action::Remove ? Step::Remove : Step::Quarantine;
}

std::vector<Swatch> NewSwatches(const std::vector<Swatch>& now, const std::set<std::string>& known) {
    std::vector<Swatch> out;
    for (const Swatch& s : now) {
        if (!known.count(Identity(s))) out.push_back(s);
    }
    return out;
}

bool LooksLikeLibrary(const Swatch& s) {
    static const std::regex section(R"(^(Colors|Gradients|Patterns) [0-9]+$)");
    return std::regex_match(s.name, section);
}

std::vector<Swatch> Candidates(const std::vector<Swatch>& all, const Options& o) {
    std::vector<Swatch> out;
    for (const Swatch& s : all) {
        Reason ignored;
        if (AlwaysKept(s, o, &ignored) || !Guarded(s.kind, o) || !LooksLikeLibrary(s)) continue;
        out.push_back(s);
    }
    return out;
}

} // namespace ipt::swatch_guard
