#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Actions.h"

#include <string>
#include <vector>

using namespace ipt;
using namespace ipt::layers_panel;

TEST_CASE("columns by name, and a row's state in each", "[layers-panel]") {
    CHECK(ColumnNamed("visible") == Column::Visible);
    CHECK(ColumnNamed("locked") == Column::Locked);
    CHECK_FALSE(ColumnNamed("selected").has_value());
    Node n;
    CHECK(On(n, Column::Visible));
    CHECK(On(n, Column::Locked)); // unlocked
    n.visible = false;
    n.locked = true;
    CHECK_FALSE(On(n, Column::Visible));
    CHECK_FALSE(On(n, Column::Locked));
}

TEST_CASE("Alt-click: the others go off and the clicked row stays on", "[layers-panel]") {
    const Others o = AltClick({ true, true, false, true }, 1);
    CHECK(o.offOthers);
    CHECK(o.on == std::vector<bool>{ false, true, false, false });
}

TEST_CASE("Alt-click on a row that was off turns it on as the others go off", "[layers-panel]") {
    const Others o = AltClick({ true, false, true }, 1);
    CHECK(o.offOthers);
    CHECK(o.on == std::vector<bool>{ false, true, false });
}

TEST_CASE("Alt-click with every other row off already brings them all on", "[layers-panel]") {
    const Others o = AltClick({ false, true, false }, 1);
    CHECK_FALSE(o.offOthers);
    CHECK(o.on == std::vector<bool>{ true, true, true });
    // The clicked row's own state does not count.
    CHECK(AltClick({ false, false, false }, 2).on == std::vector<bool>{ true, true, true });
}

TEST_CASE("Alt-click on the only row keeps it on", "[layers-panel]") {
    const Others o = AltClick({ false }, 0);
    CHECK_FALSE(o.offOthers);
    CHECK(o.on == std::vector<bool>{ true });
}

TEST_CASE("undo steps are named for what they did", "[layers-panel]") {
    CHECK(Label(Column::Visible, false, false) == "PowerToys: Hide");
    CHECK(Label(Column::Visible, true, false) == "PowerToys: Show");
    CHECK(Label(Column::Locked, false, false) == "PowerToys: Lock");
    CHECK(Label(Column::Locked, true, false) == "PowerToys: Unlock");
    CHECK(Label(Column::Visible, false, true) == "PowerToys: Hide Others");
    CHECK(Label(Column::Visible, true, true) == "PowerToys: Show All");
    CHECK(Label(Column::Locked, false, true) == "PowerToys: Lock Others");
    CHECK(Label(Column::Locked, true, true) == "PowerToys: Unlock All");
    CHECK(RenameLabel() == "PowerToys: Rename");
}

TEST_CASE("names: a layer needs one, an object may go back to its default", "[layers-panel]") {
    CHECK_FALSE(NameProblem(Kind::Layer, "Art").has_value());
    CHECK(NameProblem(Kind::Layer, "").has_value());
    CHECK(NameProblem(Kind::Sublayer, "").has_value());
    CHECK_FALSE(NameProblem(Kind::Path, "").has_value());
    CHECK_FALSE(NameProblem(Kind::Group, "  spaced  ").has_value());
    CHECK(NameProblem(Kind::Path, "two\nlines").has_value());
    CHECK_FALSE(NameProblem(Kind::Path, std::string(kMaxName, 'a')).has_value());
    CHECK(NameProblem(Kind::Path, std::string(kMaxName + 1, 'a')).has_value());
}

TEST_CASE("a decorative row says so in its JSON", "[layers-panel]") {
    Node n;
    n.id = 3;
    n.kind = Kind::Layer;
    n.name = "End";
    CHECK_FALSE(ToJson(n).contains("decorative"));
    Node d = n;
    d.decorative = true;
    CHECK(ToJson(d)["decorative"] == true);
    CHECK(d != n);
}

TEST_CASE("the panel runs only the commands its kept keys stand for", "[layers-panel]") {
    for (const char* name : { "copy", "cut", "paste", "selectall" }) CHECK(IsPanelCommand(name));
    for (const char* name : { "", "Copy", "clear", "pasteInPlace", "close", "quit" }) CHECK_FALSE(IsPanelCommand(name));
}

TEST_CASE("an unnamed object says so in its JSON, and the walk sees the change", "[layers-panel]") {
    Node n;
    n.id = 4;
    n.kind = Kind::Path;
    n.name = "<Path>";
    CHECK_FALSE(ToJson(n).contains("unnamed"));
    Node u = n;
    u.unnamed = true;
    CHECK(ToJson(u)["unnamed"] == true);
    CHECK(u != n);
}

TEST_CASE("Power Rename's items: each {id, name}, a row once, not too many", "[layers-panel]") {
    std::vector<RenameItem> out;
    CHECK_FALSE(ReadRenames(Json::parse(R"([{"id": 3, "name": "Sky"}, {"id": 5, "name": ""}])"), out).has_value());
    REQUIRE(out.size() == 2);
    CHECK(out[0].id == 3);
    CHECK(out[0].name == "Sky");
    CHECK(out[1].id == 5);
    CHECK(out[1].name.empty());

    CHECK(ReadRenames(Json::object(), out).has_value());
    CHECK(out.empty());
    CHECK(ReadRenames(Json::array(), out).has_value());
    CHECK(ReadRenames(Json::parse(R"([{"id": 3}])"), out).has_value());
    CHECK(ReadRenames(Json::parse(R"([{"id": "3", "name": "Sky"}])"), out).has_value());
    CHECK(ReadRenames(Json::parse(R"([{"id": 3, "name": 7}])"), out).has_value());
    CHECK(ReadRenames(Json::parse(R"([3])"), out).has_value());
    CHECK(*ReadRenames(Json::parse(R"([{"id": 3, "name": "A"}, {"id": 3, "name": "B"}])"), out) == "A row is named twice.");
    CHECK(out.empty());

    Json many = Json::array();
    for (int i = 0; i <= static_cast<int>(kMaxRenames); ++i) many.push_back(Json{ { "id", i }, { "name", "x" } });
    CHECK(ReadRenames(many, out).has_value());
    many.erase(many.size() - 1);
    CHECK_FALSE(ReadRenames(many, out).has_value());
    CHECK(out.size() == kMaxRenames);
}

TEST_CASE("Power Rename is one undo step with a name of its own", "[layers-panel]") {
    CHECK(PowerRenameLabel() == "PowerToys: Power Rename");
    CHECK(PowerRenameLabel() != RenameLabel());
}
