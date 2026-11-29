#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Catalog.h"

#include <string>
#include <vector>

using namespace ipt;
using namespace ipt::command_palette;

namespace {

// A few rows shaped like the catalog module.cmake makes, written by hand.
const char* const kCatalog = R"([
  ["ruler", "View:Rulers:Show Rulers"],
  ["selectall", "Select:All"],
  ["Print", "File:Print"],
  ["ruler", "View:Rulers:Show Rulers again"],
  ["broken"],
  [7, "Edit:Undo"],
  ["outline", "View: Outline "],
  ["Enable New Rendering", "Help:Debug:Enable New Rendering"]
])";

MenuItem Item(std::string key, std::string text, std::string group, bool enabled = true) {
    MenuItem m;
    m.key = std::move(key);
    m.text = std::move(text);
    m.group = std::move(group);
    m.enabled = enabled;
    return m;
}

const Command* Find(const std::vector<Command>& list, const std::string& id) {
    for (const auto& c : list) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

} // namespace

TEST_CASE("the catalog: a title from the last part of the path, the rest as where", "[command-palette]") {
    const auto natives = ParseCatalog(Json::parse(kCatalog));
    REQUIRE(natives.size() == 4); // the second "ruler", the malformed rows and Help > Debug are left out
    CHECK(natives[0].id == "ruler");
    CHECK(natives[0].title == "Show Rulers");
    CHECK(natives[0].path == "View > Rulers");
    CHECK(natives[1].title == "All");
    CHECK(natives[1].path == "Select");
    CHECK(natives[3].title == "Outline");
    CHECK(natives[3].path == "View");
    CHECK(ParseCatalog(Json::object()).empty());
}

TEST_CASE("a menu item's text: access keys out, the shortcut after it", "[command-palette]") {
    const auto print = SplitItemText("&Print... \bCtrl+P");
    CHECK(print.title == "Print...");
    CHECK(print.shortcut == "Ctrl+P");
    CHECK(SplitItemText("Text Fill && Stro&ke Color").title == "Text Fill & Stroke Color");
    CHECK(SplitItemText("Text Fill && Stro&ke Color").shortcut.empty());
    const auto tab = SplitItemText("O&utline Stroke\tAlt+Shift+Ctrl+O");
    CHECK(tab.title == "Outline Stroke");
    CHECK(tab.shortcut == "Alt+Shift+Ctrl+O");
    CHECK(SplitItemText("").title.empty());
}

TEST_CASE("menu groups as places in the menus", "[command-palette]") {
    CHECK(GroupPath("IllustratorPowerToys Menu Group") == "Window > PowerToys");
    CHECK(GroupPath("IllustratorPowerToys Window Swatch Guard Group") == "Window > PowerToys > Swatch Guard");
    CHECK(GroupPath("IllustratorPowerToys Copy Color Group") == "Edit > Copy Color");
    CHECK(GroupPath("IllustratorPowerToys Copy Color Formats Group") == "Edit > Copy Color > Formats");
    CHECK(GroupPath("IllustratorPowerToys Preferences Extra Group") == "Edit > Preferences > Extra");
    CHECK(GroupPath("Window/Swatch Libraries") == "Window > Swatch Libraries");
    CHECK(GroupPath("Tool Palettes") == "Tool Palettes");
}

TEST_CASE("only menu items that run something are commands", "[command-palette]") {
    CHECK(RunsSomething(Item("Adobe Commenting Palette", "Comments", "Tool Palettes")));
    CHECK_FALSE(RunsSomething(Item("Adobe Separator", "", "Services Menu Group Separator Group")));
    CHECK_FALSE(RunsSomething(Item("GenerativeTextTopSeparator", "-", "Type Plugins1")));
    CHECK_FALSE(RunsSomething(Item("Services SubMenu", "Extensions", "Services Menu Group")));
    CHECK_FALSE(RunsSomething(Item("_GenericPluginMenuItem 36", "Repeat", "RepeatOptionsMenuGroup")));
    CHECK_FALSE(RunsSomething(Item("", "Orphan", "Somewhere")));
}

TEST_CASE("natives take their menu item's label, shortcut and state; the rest come after", "[command-palette]") {
    const auto natives = ParseCatalog(Json::parse(kCatalog));
    const std::vector<MenuItem> items{
        Item("Print", "&Print... \bCtrl+P", "Print", false),
        Item("Adobe Commenting Palette", "Comments", "Tool Palettes"),
        Item("Adobe Commenting Palette", "Comments", "Tool Palettes"), // listed twice: once in the palette
        Item("IllustratorPowerToys swatch-guard.trust", "Trust Current Swatches", "IllustratorPowerToys Window Swatch Guard Group"),
        Item("IllustratorPowerToys command-palette.show", "Command Palette", "IllustratorPowerToys Menu Group"),
        Item("IllustratorPowerToys Window Swatch Guard Submenu", "Swatch Guard", "IllustratorPowerToys Menu Group"),
        Item("Adobe Separator", "", "Somewhere"),
    };
    const auto list = Merge(natives, items);
    REQUIRE(list.size() == 6);
    CHECK(list[0].id == "ruler"); // natives first, in catalog order

    const Command* print = Find(list, "Print");
    REQUIRE(print);
    CHECK(print->title == "Print...");
    CHECK(print->shortcut == "Ctrl+P");
    CHECK(print->path == "File");
    CHECK_FALSE(print->enabled);
    CHECK(print->hasState);

    const Command* ruler = Find(list, "ruler");
    REQUIRE(ruler);
    CHECK(ruler->title == "Show Rulers"); // no menu item: the catalog's words, no state
    CHECK_FALSE(ruler->hasState);

    const Command* comments = Find(list, "item:Adobe Commenting Palette");
    REQUIRE(comments);
    CHECK(comments->source == Source::Plugin);
    CHECK(comments->key == "Adobe Commenting Palette");
    CHECK(comments->path == "Tool Palettes");

    const Command* trust = Find(list, "powertoys:swatch-guard.trust");
    REQUIRE(trust);
    CHECK(trust->source == Source::PowerToys);
    CHECK(trust->key == "swatch-guard.trust");
    CHECK(trust->path == "Window > PowerToys > Swatch Guard");

    CHECK_FALSE(Find(list, "powertoys:command-palette.show")); // the palette's own item
    CHECK_FALSE(Find(list, "powertoys:Window Swatch Guard Submenu"));

    MergeOptions nativesOnly;
    nativesOnly.includePlugins = false;
    CHECK(Merge(natives, items, nativesOnly).size() == 4);
}

TEST_CASE("recent commands: newest first, once each, at most the count", "[command-palette]") {
    std::vector<std::string> r;
    r = PushRecent(r, "a", 3);
    r = PushRecent(r, "b", 3);
    r = PushRecent(r, "a", 3);
    CHECK(r == std::vector<std::string>{ "a", "b" });
    r = PushRecent(r, "c", 3);
    r = PushRecent(r, "d", 3);
    CHECK(r == std::vector<std::string>{ "d", "c", "a" });
    CHECK(PushRecent(r, "e", 0).empty());
}
