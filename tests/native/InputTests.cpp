#include <catch2/catch_test_macros.hpp>

#include "lib/Files.h"
#include "lib/WheelScale.h"
#include "lib/WindowRules.h"

#include <string>
#include <vector>

using namespace ipt;

TEST_CASE("wheel deltas scale, keeping what rounding leaves over", "[input]") {
    WheelScaler s;
    CHECK(s.Scale(120, 2.0, 1) == 240);
    CHECK(s.Scale(-120, 2.5, 1) == -300);
    CHECK(s.Scale(120, 1.0, 1) == 120);
    // Precision touchpads send small deltas: 1.25 x 3 is 3.75, then the
    // leftover 0.75 carries into the next.
    WheelScaler t;
    CHECK(t.Scale(3, 1.25, 7) == 3); // 3.75: 0.75 left over
    CHECK(t.Scale(3, 1.25, 7) == 4); // 4.5: 0.5 left over
    CHECK(t.Scale(3, 1.25, 7) == 4); // 4.25
    CHECK(t.Scale(3, 1.25, 7) == 4); // 4.0: four events of 3.75 give all 15
}

TEST_CASE("leftovers are kept per window and per direction", "[input]") {
    WheelScaler s;
    CHECK(s.Scale(1, 1.5, 1) == 1);  // rest 0.5 for window 1
    CHECK(s.Scale(1, 1.5, 2) == 1);  // window 2 has its own
    CHECK(s.Scale(1, 1.5, 1) == 2);  // 1.5 + 0.5
    CHECK(s.Scale(1, 1.5, 1) == 1);  // rest 0.5 again
    CHECK(s.Scale(-1, 1.5, 1) == -1); // the other way: the leftover is dropped
}

TEST_CASE("scaled deltas stay within 16 bits", "[input]") {
    WheelScaler s;
    CHECK(s.Scale(30000, 5.0, 1) == WheelScaler::kMax);
    CHECK(s.Scale(-30000, 5.0, 1) == WheelScaler::kMin);
    CHECK(s.Scale(0, 5.0, 1) == 0);
    CHECK(s.Scale(120, 0.0, 1) == 120); // a nonsense factor changes nothing
}

TEST_CASE("many windows share eight slots", "[input]") {
    WheelScaler s;
    for (std::uintptr_t w = 1; w <= 20; ++w) CHECK(s.Scale(1, 1.5, w) == 1);
    CHECK(s.Scale(1, 1.5, 20) == 2); // the latest windows keep their leftovers
}

TEST_CASE("window rules from the shipped file", "[input]") {
    const auto text = files::Read(IPT_SOURCE_DIR "/core/platform/window-classes.json");
    REQUIRE(text.has_value());
    std::vector<std::string> problems;
    const WindowRules rules = WindowRules::Parse(Json::parse(*text), "windows", &problems);
    CHECK(problems.empty());
    CHECK(rules.Count() == 8);
    using C = std::vector<std::string>;
    CHECK(rules.Classify(C{ "#32768" }) == WindowKind::Menu);
    CHECK(rules.Classify(C{ "DroverLord - Window Class", "#32770" }) == WindowKind::Dialog);
    CHECK(rules.Classify(C{ "DroverLord - Window Class", "OWL.Document", "MDIClient", "illustrator" }) == WindowKind::Canvas);
    CHECK(rules.Classify(C{ "Chrome_RenderWidgetHostHWND", "CefBrowserWindow", "{guid}", "OWL.Palette", "OWL.Dock" }) ==
          WindowKind::CepPanel);
    CHECK(rules.Classify(C{ "Chrome_RenderWidgetHostHWND", "CefBrowserWindow", "PLUGPLUG_UI_NATIVE_WINDOW_CLASS_NAME" }) ==
          WindowKind::CepWindow);
    CHECK(rules.Classify(C{ "DroverLord - Window Class", "OWL.Palette", "OWL.Dock", "illustrator" }) == WindowKind::Panel);
    CHECK(rules.Classify(C{ "DroverLord - Window Class", "OWL.Toolbar", "OWL.Dock" }) == WindowKind::Toolbar);
    CHECK(rules.Classify(C{ "OWL.ApplicationBar", "illustrator" }) == WindowKind::AppBar);
    CHECK(rules.Classify(C{ "Notepad" }) == WindowKind::Other);
    CHECK(rules.Classify(C{}) == WindowKind::Other);
    // The first rule wins: a panel inside a dialog is the dialog.
    CHECK(rules.Classify(C{ "x", "OWL.Palette", "#32770" }) == WindowKind::Dialog);
}

TEST_CASE("broken rules are skipped and reported", "[input]") {
    const Json file = Json::parse(R"({ "windows": { "rules": [
        { "kind": "canvas", "ancestorClass": "OWL.Document" },
        { "kind": "spaceship", "class": "X" },
        { "kind": "panel" } ] } })");
    std::vector<std::string> problems;
    const WindowRules rules = WindowRules::Parse(file, "windows", &problems);
    CHECK(rules.Count() == 1);
    CHECK(problems.size() == 2);
    CHECK(WindowRules::Parse(file, "mac", &problems).Count() == 0);
    CHECK(std::string(WindowKindName(WindowKind::CepPanel)) == "cepPanel");
    CHECK(KindFromName("appBar") == WindowKind::AppBar);
}
