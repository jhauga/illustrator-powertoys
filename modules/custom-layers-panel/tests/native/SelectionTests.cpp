#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Selection.h"

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

using namespace ipt;
using namespace ipt::layers_panel;

TEST_CASE("selection marks: leaves are selected by any part of them", "[layers-panel]") {
    CHECK(MarkOf(Kind::Path, false, false) == Mark::None);
    CHECK(MarkOf(Kind::Path, true, false) == Mark::Full); // some points selected
    CHECK(MarkOf(Kind::Path, true, true) == Mark::Full);
    CHECK(MarkOf(Kind::Text, true, false) == Mark::Full);
    CHECK(MarkOf(Kind::Placed, true, true) == Mark::Full);
}

TEST_CASE("selection marks: a row holding others is selected only whole", "[layers-panel]") {
    for (const Kind k : { Kind::Layer, Kind::Sublayer, Kind::Group, Kind::ClipGroup, Kind::Compound }) {
        CHECK(Holds(k));
        CHECK(MarkOf(k, false, false) == Mark::None);
        CHECK(MarkOf(k, true, false) == Mark::Partial);
        CHECK(MarkOf(k, true, true) == Mark::Full);
    }
    CHECK_FALSE(Holds(Kind::Symbol));
    CHECK_FALSE(Holds(Kind::Path));
}

TEST_CASE("the selection as the panel gets it", "[layers-panel]") {
    Selection s;
    s.selected = { 4, 9 };
    s.partial = { 1 };
    s.current = 1;
    const Json j = SelectionJson(s, 7, "document");
    CHECK(j["version"] == 7);
    CHECK(j["cause"] == "document");
    CHECK(j["selected"] == Json::array({ 4, 9 }));
    CHECK(j["partial"] == Json::array({ 1 }));
    CHECK(j["current"] == 1);
    Selection same = s;
    CHECK(same == s);
    same.current = 2;
    CHECK(same != s);
}

TEST_CASE("select modes by name", "[layers-panel]") {
    CHECK(SelectModeNamed("replace") == SelectMode::Replace);
    CHECK(SelectModeNamed("add") == SelectMode::Add);
    CHECK(SelectModeNamed("toggle") == SelectMode::Toggle);
    CHECK_FALSE(SelectModeNamed("range").has_value());
}

TEST_CASE("a plain click replaces the selection with the rows asked for", "[layers-panel]") {
    const SelectPlan p = PlanSelect(SelectMode::Replace, { { 3, Mark::Full }, { 4, Mark::None }, { 5, Mark::Partial } });
    CHECK(p.clearFirst);
    CHECK(p.select == std::vector<int>{ 3, 4, 5 });
    CHECK(p.deselect.empty());
}

TEST_CASE("adding selects what is not selected already", "[layers-panel]") {
    const SelectPlan p = PlanSelect(SelectMode::Add, { { 3, Mark::Full }, { 4, Mark::None }, { 5, Mark::Partial } });
    CHECK_FALSE(p.clearFirst);
    CHECK(p.select == std::vector<int>{ 4, 5 });
    CHECK(p.deselect.empty());
}

TEST_CASE("toggling deselects a selected row and selects the rest whole", "[layers-panel]") {
    const SelectPlan p = PlanSelect(SelectMode::Toggle, { { 3, Mark::Full }, { 4, Mark::None }, { 5, Mark::Partial } });
    CHECK_FALSE(p.clearFirst);
    CHECK(p.select == std::vector<int>{ 4, 5 });
    CHECK(p.deselect == std::vector<int>{ 3 });
}

// A layer as children: 1 is Art's layer group, holding sublayers 2 and 3,
// a group 4 and a path 5; 6 is in sublayer 2, 7 in sublayer 3, and 8 in
// group 4. selected: the ids whose own kArtSelected bit is set.
namespace {
const std::map<int, std::vector<int>> kChildren{ { 1, { 2, 3, 4, 5 } }, { 2, { 6 } }, { 3, { 7 } }, { 4, { 8 } } };
bool HoldsIn(int layer, const std::set<int>& selected) {
    const auto first = [](int id) {
        const auto it = kChildren.find(id);
        return it == kChildren.end() || it->second.empty() ? 0 : it->second.front();
    };
    const auto next = [](int id) {
        for (const auto& [parent, kids] : kChildren) {
            for (std::size_t i = 0; i + 1 < kids.size(); ++i) {
                if (kids[i] == id) return kids[i + 1];
            }
        }
        return 0;
    };
    const auto isLayerGroup = [](int id) { return id == 2 || id == 3; };
    const auto own = [&](int id) { return selected.count(id) > 0; };
    std::function<bool(int)> sublayer = [&](int id) { return LayerHolds(id, first, next, isLayerGroup, own, sublayer); };
    return LayerHolds(layer, first, next, isLayerGroup, own, sublayer);
}
} // namespace

TEST_CASE("a layer holds a selection when art on it is selected", "[layers-panel]") {
    CHECK_FALSE(HoldsIn(1, {}));
    CHECK(HoldsIn(1, { 5 }));
    CHECK(HoldsIn(1, { 4, 8 })); // a group keeps its own bit current
    CHECK(HoldsIn(1, { 6 }));    // on a sublayer
    CHECK(HoldsIn(2, { 6 }));
    CHECK_FALSE(HoldsIn(3, { 6 })); // the sublayer beside it holds nothing
    CHECK_FALSE(HoldsIn(2, { 5 }));
}

TEST_CASE("a sublayer's own bit does not make it, or its layer, hold a selection", "[layers-panel]") {
    // The bit stays set after its art is deselected, once the layer's row
    // has selected all of it; it marked every sublayer of that layer.
    CHECK_FALSE(HoldsIn(1, { 2, 3 }));
    CHECK_FALSE(HoldsIn(2, { 2 }));
    CHECK(HoldsIn(1, { 2, 3, 7 }));
    CHECK_FALSE(HoldsIn(2, { 2, 3, 7 }));
}

TEST_CASE("a layer's mark comes from the art in it, not its bits", "[layers-panel]") {
    CHECK(LayerMark(false, false) == Mark::None);
    CHECK(LayerMark(false, true) == Mark::None); // a stale bit with nothing in it selected
    CHECK(LayerMark(true, false) == Mark::Partial);
    CHECK(LayerMark(true, true) == Mark::Full);
}
