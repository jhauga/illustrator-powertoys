#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Selection.h"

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
