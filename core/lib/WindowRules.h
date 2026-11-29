// What kind of window is under the pointer, by rules kept as data
// (core/platform/window-classes.json): the window's class and its
// ancestors' classes in, a WindowKind out. First matching rule wins;
// nothing matching is Other. Built for the input hook: classifying neither
// allocates nor throws.
#pragma once

#include <ipt/Input.h>
#include <ipt/Json.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

WindowKind KindFromName(std::string_view name);

class WindowRules {
public:
    struct Rule {
        WindowKind kind = WindowKind::Other;
        std::string selfClass;     // "class": the window itself
        std::string ancestorClass; // the window or any ancestor
        std::string alsoAncestorClass; // "andAncestorClass": and this one too
    };

    // The rules for one system ("windows" or "mac") from the file's JSON.
    // Unknown kinds and rules naming no class are skipped and reported.
    static WindowRules Parse(const Json& file, std::string_view system, std::vector<std::string>* problems = nullptr);

    // chain[0] is the window under the pointer, then its parent, and so on.
    WindowKind Classify(const char* const* chain, std::size_t count) const;
    WindowKind Classify(const std::vector<std::string>& chain) const;

    std::size_t Count() const { return rules_.size(); }

private:
    std::vector<Rule> rules_;
};

} // namespace ipt
