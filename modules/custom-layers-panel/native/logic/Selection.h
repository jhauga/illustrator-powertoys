// The Custom Layers Panel's selection without the SDK: how a row is marked
// (selected, or holding something selected), what the panel is sent, and
// what a click in the panel selects and deselects.
#pragma once

#include "Tree.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ipt::layers_panel {

enum class Mark { None, Partial, Full };

// Layers, groups and compound paths hold other rows; the rest are leaves.
bool Holds(Kind kind);

// A row's mark from its kArtSelected and kArtFullySelected bits. A leaf
// with any of it selected is selected (a path with some points selected
// is, as in the native panel); a row that holds others is selected only
// when all of it is, and partial otherwise.
Mark MarkOf(Kind kind, bool selected, bool fully);

// Whether anything on a layer is selected. Not Illustrator's own word for
// the layer: once a layer's row has selected all of it, LayerHasSelectedArt
// and the kArtSelected bit of each sublayer's group stay set after that art
// is deselected, which marked every sublayer as holding a selection. So: a
// child's own kArtSelected bit (groups and compound paths keep theirs
// current), and for a sublayer's group, whether anything on that sublayer
// is (sublayer, which the caller can remember). Generic over the handle, so
// the rule is tested without the SDK; a null handle ends the children.
template <typename H, typename FirstChild, typename Next, typename IsLayerGroup, typename Selected, typename Sublayer>
bool LayerHolds(H group, FirstChild firstChild, Next next, IsLayerGroup isLayerGroup, Selected selected, Sublayer sublayer) {
    for (H child = firstChild(group); child; child = next(child)) {
        if (isLayerGroup(child) ? sublayer(child) : selected(child)) return true;
    }
    return false;
}

// A layer's or sublayer's mark: selected when all of it is (its group's
// kArtFullySelected bit) and something in it is; holding a selection when
// only something is; nothing else, whatever the bits say.
Mark LayerMark(bool holds, bool fully);

// What the panel is sent: the rows it holds that are selected, and those
// holding something selected, each in id order; and the current layer's
// row, or 0 when the panel does not hold it.
struct Selection {
    std::vector<int> selected;
    std::vector<int> partial;
    int current = 0;
    bool operator==(const Selection& o) const {
        return selected == o.selected && partial == o.partial && current == o.current;
    }
    bool operator!=(const Selection& o) const { return !(*this == o); }
};

// {"version", "cause": "panel" | "document", "selected", "partial", "current"}
Json SelectionJson(const Selection& s, int version, const std::string& cause);

enum class SelectMode { Replace, Add, Toggle };

// "replace", "add" or "toggle"; nullopt for anything else.
std::optional<SelectMode> SelectModeNamed(const std::string& name);

// A click: replace selects only the rows asked for; add selects them as
// well; toggle deselects each that is selected and selects each that is
// not (a partial row is not yet selected, so it is selected whole).
struct SelectPlan {
    bool clearFirst = false;
    std::vector<int> select;
    std::vector<int> deselect;
};
SelectPlan PlanSelect(SelectMode mode, const std::vector<std::pair<int, Mark>>& rows);

// The most rows one request may name.
inline constexpr std::size_t kMaxSelect = 20000;

} // namespace ipt::layers_panel
