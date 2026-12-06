#include "Selection.h"

namespace ipt::layers_panel {

bool Holds(Kind kind) { return Opens(kind) || kind == Kind::Compound; }

Mark MarkOf(Kind kind, bool selected, bool fully) {
    if (!selected && !fully) return Mark::None;
    if (!Holds(kind) || fully) return Mark::Full;
    return Mark::Partial;
}

Mark LayerMark(bool holds, bool fully) {
    if (!holds) return Mark::None;
    return fully ? Mark::Full : Mark::Partial;
}

Json SelectionJson(const Selection& s, int version, const std::string& cause) {
    return Json{ { "version", version },
                 { "cause", cause },
                 { "selected", s.selected },
                 { "partial", s.partial },
                 { "current", s.current } };
}

std::optional<SelectMode> SelectModeNamed(const std::string& name) {
    if (name == "replace") return SelectMode::Replace;
    if (name == "add") return SelectMode::Add;
    if (name == "toggle") return SelectMode::Toggle;
    return std::nullopt;
}

SelectPlan PlanSelect(SelectMode mode, const std::vector<std::pair<int, Mark>>& rows) {
    SelectPlan plan;
    plan.clearFirst = mode == SelectMode::Replace;
    for (const auto& [id, mark] : rows) {
        if (mode == SelectMode::Toggle && mark == Mark::Full) plan.deselect.push_back(id);
        else if (mode == SelectMode::Replace || mark != Mark::Full) plan.select.push_back(id);
    }
    return plan;
}

} // namespace ipt::layers_panel
