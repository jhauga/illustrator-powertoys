#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Guard.h"

#include "lib/Files.h"
#include "lib/WindowRules.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace ipt;
using namespace ipt::swatch_guard;

namespace {

Swatch Make(std::string name, Kind kind, std::string definition, std::string group = {}) {
    return Swatch{ std::move(name), std::move(group), kind, std::move(definition) };
}

// A click in an HTML panel `ago` seconds before a change at 0.
Signals PanelClick(double ago) {
    Signals s;
    s.hasPointer = true;
    s.pointerAt = -ago;
    s.pointerWindow = WindowKind::CepPanel;
    return s;
}

Paint Fill(std::string fill) {
    Paint p;
    p.fill = std::move(fill);
    return p;
}

// A click in a native panel `ago` seconds before a change at 0, with these
// swatches in the swatch libraries open in panels.
Signals NativeClick(double ago, const std::vector<Swatch>& libraries) {
    Signals s;
    s.hasPointer = true;
    s.pointerAt = -ago;
    s.pointerWindow = WindowKind::Panel;
    for (const Swatch& l : libraries) s.openLibrarySwatches.insert(LibraryKey(l));
    return s;
}

// Selected art painted with `fill`.
Paint SelectedFill(std::string fill) {
    Paint p = Fill(std::move(fill));
    p.selected = true;
    return p;
}

const Swatch kGradient = Make("Gradients 1", Kind::Gradient, "gradient \"Gradients 1\"");

} // namespace

// Every swatch list change of the S4 sitting that added swatches, replayed
// with the window under the last click classified by the shipped rules,
// exactly as the input hook classifies it. The probe could not list the
// open swatch libraries (its log has -1), so none are open here; step 16
// with its library open is a case of its own below.
TEST_CASE("the S4 sitting's changes, replayed", "[swatch-guard]") {
    const auto rulesText = files::Read(IPT_SOURCE_DIR "/core/platform/window-classes.json");
    const auto fixtureText = files::Read(IPT_SOURCE_DIR "/modules/swatch-guard/tests/native/s4-sequences.json");
    REQUIRE(rulesText.has_value());
    REQUIRE(fixtureText.has_value());
    const WindowRules rules = WindowRules::Parse(Json::parse(*rulesText), "windows");
    const Json fixture = Json::parse(*fixtureText);
    const Options o;

    int library = 0, kept = 0;
    for (const Json& e : fixture.at("events")) {
        Signals signals;
        if (e.at("pointer").is_object()) {
            signals.hasPointer = true;
            signals.pointerAt = -e["pointer"]["agoMs"].get<double>() / 1000.0;
            signals.pointerWindow = rules.Classify(e["pointer"]["chain"].get<std::vector<std::string>>());
        }
        for (const Json& c : e.at("commands")) {
            signals.lastCommandAt = std::max(signals.lastCommandAt, -c["agoMs"].get<double>() / 1000.0);
        }
        Paint paint;
        paint.fill = e["selection"].value("fill", "none");
        paint.stroke = e["selection"].value("stroke", "none");
        const bool expectLibrary = e.at("expect") == "library";
        for (const Json& a : e.at("added")) {
            const Swatch s = Make(a["name"], KindFrom(a["kind"].get<std::string>(), a["spot"].get<bool>()), a["definition"],
                                  a["group"]);
            const Decision d = Classify(s, signals, 0.0, paint, o);
            INFO("step " << e["step"].get<int>() << " (" << e["action"].get<std::string>() << "): " << s.name << " -> "
                         << ReasonName(d.reason));
            CHECK(d.library == expectLibrary);
            if (d.library) {
                ++library;
                CHECK(StepFor(s, d, o) == Step::Quarantine); // the default action
            } else {
                ++kept;
                CHECK(StepFor(s, d, o) == Step::Keep);
            }
        }
    }
    CHECK(library == 2); // the library gradient and the library pattern
    CHECK(kept >= 11);   // and every deliberate add
}

TEST_CASE("a library add needs every signal", "[swatch-guard]") {
    const Options o;
    const Paint painted = Fill(kGradient.definition);
    CHECK(Classify(kGradient, PanelClick(0.4), 0.0, painted, o).library);

    Signals none;
    CHECK(Classify(kGradient, none, 0.0, painted, o).reason == Reason::NoPanelClick);
    Signals canvas = PanelClick(0.4);
    canvas.pointerWindow = WindowKind::Canvas;
    CHECK(Classify(kGradient, canvas, 0.0, painted, o).reason == Reason::NoPanelClick);
    Signals ourWindow = PanelClick(0.4);
    ourWindow.pointerWindow = WindowKind::CepWindow; // PowerToys Settings
    CHECK(Classify(kGradient, ourWindow, 0.0, painted, o).reason == Reason::NoPanelClick);

    CHECK(Classify(kGradient, PanelClick(1.6), 0.0, painted, o).reason == Reason::TooLate);
    CHECK(Classify(kGradient, PanelClick(-0.1), 0.0, painted, o).reason == Reason::TooLate); // after the change

    Signals command = PanelClick(0.4);
    command.lastCommandAt = -0.2; // Paste, after the click
    CHECK(Classify(kGradient, command, 0.0, painted, o).reason == Reason::CommandBetween);
    Signals earlier = PanelClick(0.4);
    earlier.lastCommandAt = -0.9; // before the click: does not count
    CHECK(Classify(kGradient, earlier, 0.0, painted, o).library);

    CHECK(Classify(kGradient, PanelClick(0.4), 0.0, Fill("rgb 1.0000 0.0000 0.0000"), o).reason == Reason::NotPainted);
    Paint stroke;
    stroke.stroke = kGradient.definition;
    CHECK(Classify(kGradient, PanelClick(0.4), 0.0, stroke, o).library);
}

// A pattern library's panel (Window > Swatch Libraries) with a rectangle
// selected: each click paints the rectangle and adds the pattern's swatch.
TEST_CASE("a swatch library's click adds the swatch it paints with", "[swatch-guard]") {
    const Options o;
    const Swatch dither = Make("Dither 1", Kind::Pattern, "pattern \"Dither 1\"");
    const std::vector<Swatch> library{ dither, Make("Dither 4", Kind::Pattern, "pattern \"Dither 4\"") };
    const Paint painted = SelectedFill(dither.definition);

    const Decision d = Classify(dither, NativeClick(0.4, library), 0.0, painted, o);
    CHECK(d.library);
    CHECK(d.reason == Reason::SwatchLibrary);
    CHECK(StepFor(dither, d, o) == Step::Quarantine);

    // The definition may differ: a library's CMYK color is RGB in an RGB
    // document, so the name and the kind are what match.
    const Swatch earth = Make("C=20 M=85 Y=100 K=55", Kind::Process, "rgb 0.4314 0.1412 0.0196");
    const std::vector<Swatch> earthtone{ Make("C=20 M=85 Y=100 K=55", Kind::Process, "cmyk 0.2000 0.8500 1.0000 0.5500") };
    CHECK(Classify(earth, NativeClick(0.4, earthtone), 0.0, SelectedFill(earth.definition), o).reason == Reason::SwatchLibrary);

    // Every other signal still has to hold.
    CHECK(Classify(dither, NativeClick(1.6, library), 0.0, painted, o).reason == Reason::TooLate);
    Signals command = NativeClick(0.4, library);
    command.lastCommandAt = -0.2;
    CHECK(Classify(dither, command, 0.0, painted, o).reason == Reason::CommandBetween);
    CHECK(Classify(dither, NativeClick(0.4, library), 0.0, SelectedFill("rgb 1.0000 0.0000 0.0000"), o).reason ==
          Reason::NotPainted);
    Options allow;
    allow.allowlist = { "Dither *" };
    CHECK(Classify(dither, NativeClick(0.4, library), 0.0, painted, allow).reason == Reason::Allowlisted);
}

TEST_CASE("a native panel's click keeps a swatch no open swatch library holds", "[swatch-guard]") {
    const Options o;
    // Alt-clicking the Swatches panel's New Swatch button: a new swatch of
    // the selection's own fill, right after a native panel click.
    const Swatch made = Make("R=10 G=20 B=30", Kind::Process, "rgb 0.0392 0.0784 0.1176");
    const Paint painted = SelectedFill(made.definition);
    CHECK(Classify(made, NativeClick(0.2, {}), 0.0, painted, o).reason == Reason::NotInLibrary);
    // Late, the libraries are not read at all: the reason is the time (the
    // sitting's slow drag, 1546 ms after its click).
    CHECK(Classify(made, NativeClick(1.546, {}), 0.0, painted, o).reason == Reason::TooLate);
    const std::vector<Swatch> dither{ Make("Dither 1", Kind::Pattern, "pattern \"Dither 1\"") };
    CHECK(Classify(made, NativeClick(0.2, dither), 0.0, painted, o).reason == Reason::NotInLibrary);
    // The same name of another kind is another swatch.
    const Swatch color = Make("Dither 1", Kind::Process, "rgb 0.5000 0.5000 0.5000");
    CHECK(Classify(color, NativeClick(0.2, dither), 0.0, SelectedFill(color.definition), o).reason == Reason::NotInLibrary);
    // A click in a native panel is never taken for the Libraries panel's.
    CHECK_FALSE(Classify(kGradient, NativeClick(0.4, {}), 0.0, SelectedFill(kGradient.definition), o).library);
}

// S4's step 16: a swatch library's color clicked with nothing selected
// (which adds nothing, but becomes the paint new art takes), then dragged
// into the Swatches panel, which adds it. Kept even when the drag is quick.
TEST_CASE("a swatch dragged in from a swatch library with nothing selected stays", "[swatch-guard]") {
    const Options o;
    const Swatch dragged = Make("C=20 M=85 Y=100 K=55", Kind::Process, "rgb 0.4314 0.1412 0.0196");
    const std::vector<Swatch> earthtone{ Make("C=20 M=85 Y=100 K=55", Kind::Process, "cmyk 0.2000 0.8500 1.0000 0.5500") };
    const Paint current = Fill(dragged.definition); // nothing selected
    CHECK(Classify(dragged, NativeClick(1.95, earthtone), 0.0, current, o).reason == Reason::TooLate); // as in the sitting
    CHECK(Classify(dragged, NativeClick(0.4, earthtone), 0.0, current, o).reason == Reason::NothingSelected);
    // The Libraries panel's rule is S4's own and does not look at the selection.
    const Paint nothing = Fill(kGradient.definition);
    CHECK(Classify(kGradient, PanelClick(0.4), 0.0, nothing, o).library);
}

TEST_CASE("the person's lists and the quarantine group always keep", "[swatch-guard]") {
    Options o;
    o.allowlist = { "Brand *" };
    o.protectedGroups = { "Corporate" };
    const Swatch brand = Make("Brand Blue", Kind::Gradient, "gradient \"Brand Blue\"");
    const Swatch grouped = Make("Gradients 2", Kind::Gradient, "gradient \"Gradients 2\"", "corporate");
    const Swatch quarantined = Make("Gradients 3", Kind::Gradient, "gradient \"Gradients 3\"", "Swatch Guard");
    const Swatch none = Make("[None]", Kind::Other, "none");
    const Signals click = PanelClick(0.3);
    CHECK(Classify(brand, click, 0.0, Fill(brand.definition), o).reason == Reason::Allowlisted);
    CHECK(Classify(grouped, click, 0.0, Fill(grouped.definition), o).reason == Reason::ProtectedGroup);
    CHECK(Classify(quarantined, click, 0.0, Fill(quarantined.definition), o).reason == Reason::InQuarantine);
    CHECK(Classify(none, click, 0.0, Fill("none"), o).reason == Reason::NotPaint);
}

TEST_CASE("what is done with a library swatch, by kind", "[swatch-guard]") {
    Options o;
    Decision library;
    library.library = true;
    library.reason = Reason::Library;
    const Swatch spot = Make("Spot", Kind::Spot, "custom \"Spot\"");
    const Swatch global = Make("Global", Kind::Global, "custom \"Global\"");
    const Swatch pattern = Make("Patterns 1", Kind::Pattern, "pattern \"Patterns 1\"");
    CHECK(StepFor(kGradient, library, o) == Step::Quarantine);
    CHECK(StepFor(spot, library, o) == Step::Keep); // in use, it would turn art into process color
    CHECK(StepFor(global, library, o) == Step::Quarantine);
    o.guardSpotColors = true;
    CHECK(StepFor(spot, library, o) == Step::Quarantine);
    o.action = Action::Remove;
    CHECK(StepFor(pattern, library, o) == Step::Remove);
    o.guardPatterns = false;
    CHECK(StepFor(pattern, library, o) == Step::Keep);
    o.guardColors = false;
    CHECK(StepFor(global, library, o) == Step::Keep);
    CHECK(StepFor(kGradient, Decision{}, o) == Step::Keep); // not a library add
}

TEST_CASE("glob patterns", "[swatch-guard]") {
    CHECK(GlobMatch("Brand *", "Brand Blue"));
    CHECK(GlobMatch("brand *", "BRAND BLUE"));
    CHECK(GlobMatch("Brand *", "Brand "));
    CHECK_FALSE(GlobMatch("Brand *", "Brand"));
    CHECK(GlobMatch("*", ""));
    CHECK(GlobMatch("C=? M=*", "C=0 M=100 Y=0 K=0"));
    CHECK_FALSE(GlobMatch("C=? M=*", "C=10 M=100"));
    CHECK(GlobMatch("*Logo*", "Old Logo Red"));
    CHECK(GlobMatch("a*b*c", "aXXbYYc"));
    CHECK_FALSE(GlobMatch("a*b*c", "aXXbYY"));
    CHECK(GlobMatch("Exact", "exact"));
}

TEST_CASE("settings become options", "[swatch-guard]") {
    const Options d = OptionsFrom(Json::object());
    CHECK(d.action == Action::Quarantine);
    CHECK(d.quarantineGroup == "Swatch Guard");
    CHECK(d.originWindowMs == 1500);
    CHECK_FALSE(d.guardSpotColors);
    const Options o = OptionsFrom(Json::parse(R"({
        "guardColors": false, "guardSpotColors": true, "action": "remove", "quarantineGroup": "",
        "allowlist": ["Brand *", "", 7], "protectedGroups": ["Corporate"], "originWindowMs": 50 })"));
    CHECK_FALSE(o.guardColors);
    CHECK(o.guardSpotColors);
    CHECK(o.action == Action::Remove);
    CHECK(o.quarantineGroup == "Swatch Guard"); // an empty name keeps the default
    CHECK(o.allowlist == std::vector<std::string>{ "Brand *" });
    CHECK(o.protectedGroups == std::vector<std::string>{ "Corporate" });
    CHECK(o.originWindowMs == 100);
}

TEST_CASE("new swatches are the ones not known", "[swatch-guard]") {
    const Swatch a = Make("Orange", Kind::Process, "rgb 0.9 0.5 0.1");
    std::set<std::string> known{ Identity(a) };
    Swatch moved = a;
    moved.group = "Swatch Guard";
    CHECK(NewSwatches({ moved }, known).empty()); // moving between groups is not new
    Swatch renamed = a;
    renamed.name = "Orange 2";
    Swatch redefined = a;
    redefined.definition = "rgb 0.1 0.5 0.9";
    CHECK(NewSwatches({ a, renamed, redefined }, known).size() == 2);
}

TEST_CASE("Clean Now proposes swatches named like a library's sections", "[swatch-guard]") {
    Options o;
    o.allowlist = { "Gradients 9" };
    const std::vector<Swatch> all{
        Make("Gradients 1", Kind::Gradient, "gradient \"Gradients 1\""),
        Make("Patterns 12", Kind::Pattern, "pattern \"Patterns 12\""),
        Make("Colors 3", Kind::Process, "rgb 0.2 0.4 0.6"),
        Make("Colors 4", Kind::Spot, "custom \"Colors 4\""),                         // spot: not guarded
        Make("Gradients 5", Kind::Gradient, "gradient \"Gradients 5\"", "Swatch Guard"), // already in quarantine
        Make("Gradients 9", Kind::Gradient, "gradient \"Gradients 9\""),             // allowlisted
        Make("Gradients", Kind::Gradient, "gradient \"Gradients\""),
        Make("My Gradients 1", Kind::Gradient, "gradient \"My Gradients 1\""),
        Make("Orchid 2", Kind::Gradient, "gradient \"Orchid 2\""),
    };
    std::vector<std::string> names;
    for (const auto& s : Candidates(all, o)) names.push_back(s.name);
    CHECK(names == std::vector<std::string>{ "Gradients 1", "Patterns 12", "Colors 3" });
}
