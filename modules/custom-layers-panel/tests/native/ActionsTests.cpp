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
