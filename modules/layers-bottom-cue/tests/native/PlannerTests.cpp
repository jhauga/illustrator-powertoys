#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Planner.h"

using namespace ipt::bottom_cue;

namespace {

const std::string kName = "end";

Layer Ordinary(std::string title, bool current = false) {
    Layer l;
    l.title = std::move(title);
    l.current = current;
    l.hasArt = true;
    l.color = Rgb{ 0x4F00, 0x8A00, 0xFF00 };
    return l;
}

// A marker as the module leaves it.
Layer Marker() {
    Layer l;
    l.marker = true;
    l.visible = false;
    l.editable = false;
    l.printable = false;
    l.title = kName;
    l.color = kMarkerColor;
    return l;
}

Options Markers() {
    Options o;
    o.mode = Mode::EndMarker;
    o.markerName = kName;
    return o;
}

Options Highlights() {
    Options o = Markers();
    o.mode = Mode::BottomHighlight;
    return o;
}

using Steps = std::vector<Action>;

} // namespace

TEST_CASE("a hex color becomes 16-bit channels", "[bottom-cue]") {
    CHECK(ParseHex("#FF00FF") == Rgb{ 0xFFFF, 0, 0xFFFF });
    CHECK(ParseHex("#1a2B3c") == Rgb{ 0x1A1A, 0x2B2B, 0x3C3C });
    CHECK_FALSE(ParseHex("FF00FF").has_value());
    CHECK_FALSE(ParseHex("#GG0000").has_value());
}

TEST_CASE("end marker: created, and left alone once right", "[bottom-cue]") {
    CHECK(Plan({ Ordinary("Layer 1", true) }, Markers()) == Steps{ { Step::CreateMarker, -1 } });
    CHECK(Plan({ Ordinary("Layer 1", true), Ordinary("Layer 2"), Marker() }, Markers()).empty());
}

TEST_CASE("end marker: kept last", "[bottom-cue]") {
    // A layer dragged under the marker, or pasted below it.
    CHECK(Plan({ Ordinary("A", true), Marker(), Ordinary("B") }, Markers()) == Steps{ { Step::MoveMarkerLast, 1 } });
    CHECK(Plan({ Marker(), Ordinary("A", true) }, Markers()) == Steps{ { Step::MoveMarkerLast, 0 } });
}

TEST_CASE("end marker: two markers after documents merged keep the bottom one", "[bottom-cue]") {
    CHECK(Plan({ Ordinary("A", true), Marker(), Ordinary("B"), Marker() }, Markers()) == Steps{ { Step::DeleteMarker, 1 } });
    CHECK(Plan({ Marker(), Ordinary("A", true), Marker(), Ordinary("B") }, Markers()) ==
          Steps{ { Step::DeleteMarker, 0 }, { Step::MoveMarkerLast, 2 } });
}

TEST_CASE("end marker: properties the person changed are put back", "[bottom-cue]") {
    for (int which = 0; which < 5; ++which) {
        Layer m = Marker();
        if (which == 0) m.visible = true;
        if (which == 1) m.editable = true;
        if (which == 2) m.printable = true;
        if (which == 3) m.title = "renamed";
        if (which == 4) m.color = Rgb{ 1, 2, 3 };
        CHECK(Plan({ Ordinary("A", true), m }, Markers()) == Steps{ { Step::FixMarker, 1 } });
    }
    // A new marker name in the settings is a property too.
    Options renamed = Markers();
    renamed.markerName = "bottom";
    CHECK(Plan({ Ordinary("A", true), Marker() }, renamed) == Steps{ { Step::FixMarker, 1 } });
}

TEST_CASE("end marker: never the current layer", "[bottom-cue]") {
    Layer current = Marker();
    current.current = true;
    // The layer above it was deleted: the next layer up becomes current.
    CHECK(Plan({ Ordinary("A"), Ordinary("B"), current }, Markers()) == Steps{ { Step::MakeCurrent, 1 } });
    // The only layer left: a Layer 1 above it first, and that is current.
    CHECK(Plan({ current }, Markers()) == Steps{ { Step::CreateLayer, -1 } });
    CHECK(Plan({ Marker() }, Markers()) == Steps{ { Step::CreateLayer, -1 } });
}

TEST_CASE("end marker: one that receives art is adopted, and a new one made", "[bottom-cue]") {
    Layer filled = Marker();
    filled.hasArt = true;
    CHECK(Plan({ Ordinary("A", true), filled }, Markers()) == Steps{ { Step::Adopt, 1 }, { Step::CreateMarker, -1 } });
    // Adopted above a good marker: the marker stays.
    CHECK(Plan({ filled, Ordinary("A", true), Marker() }, Markers()) == Steps{ { Step::Adopt, 0 } });
    // Adopted below the marker: the marker moves under it.
    CHECK(Plan({ Ordinary("A", true), Marker(), filled }, Markers()) == Steps{ { Step::Adopt, 2 }, { Step::MoveMarkerLast, 1 } });
}

TEST_CASE("end marker: colors from the highlight mode go back", "[bottom-cue]") {
    Layer highlighted = Ordinary("B");
    highlighted.recolored = true;
    CHECK(Plan({ Ordinary("A", true), highlighted }, Markers()) ==
          Steps{ { Step::RestoreColor, 1 }, { Step::CreateMarker, -1 } });
}

TEST_CASE("bottom highlight: the bottom layer, and only it", "[bottom-cue]") {
    const Options o = Highlights();
    CHECK(Plan({ Ordinary("A", true), Ordinary("B") }, o) == Steps{ { Step::Highlight, 1 } });

    Layer done = Ordinary("B");
    done.recolored = true;
    done.color = o.highlight;
    CHECK(Plan({ Ordinary("A", true), done }, o).empty());

    // A new layer went under it: the old bottom gets its color back.
    CHECK(Plan({ Ordinary("A", true), done, Ordinary("C") }, o) == Steps{ { Step::RestoreColor, 1 }, { Step::Highlight, 2 } });

    // The person picked another color in Layer Options, or the setting
    // changed: highlighted again (the core keeps the person's color).
    Layer changed = done;
    changed.color = Rgb{ 1, 2, 3 };
    CHECK(Plan({ Ordinary("A", true), changed }, o) == Steps{ { Step::Highlight, 1 } });
}

TEST_CASE("bottom highlight: markers from the other mode go", "[bottom-cue]") {
    const Options o = Highlights();
    Layer current = Marker();
    current.current = true;
    CHECK(Plan({ Ordinary("A"), current }, o) ==
          Steps{ { Step::DeleteMarker, 1 }, { Step::Highlight, 0 }, { Step::MakeCurrent, 0 } });
    // A marker alone is kept as an ordinary layer, and highlighted.
    CHECK(Plan({ Marker() }, o) == Steps{ { Step::Adopt, 0 }, { Step::Highlight, 0 } });
}

TEST_CASE("switching off leaves no trace", "[bottom-cue]") {
    Layer highlighted = Ordinary("B");
    highlighted.recolored = true;
    CHECK(PlanClear({ Ordinary("A", true), highlighted }) == Steps{ { Step::RestoreColor, 1 } });
    CHECK(PlanClear({ Ordinary("A", true), Marker() }) == Steps{ { Step::DeleteMarker, 1 } });
    Layer current = Marker();
    current.current = true;
    CHECK(PlanClear({ Ordinary("A"), Ordinary("B"), current }) == Steps{ { Step::DeleteMarker, 2 }, { Step::MakeCurrent, 1 } });
    CHECK(PlanClear({ Marker() }) == Steps{ { Step::Adopt, 0 } }); // a document needs one layer
    Layer filled = Marker();
    filled.hasArt = true;
    CHECK(PlanClear({ Ordinary("A", true), filled }) == Steps{ { Step::Adopt, 1 } });
    CHECK(PlanClear({ Ordinary("A", true) }).empty());
}

TEST_CASE("hundreds of layers: the plan stays small", "[bottom-cue]") {
    std::vector<Layer> many;
    for (int i = 0; i < 500; ++i) many.push_back(Ordinary("L" + std::to_string(i), i == 0));
    many.push_back(Marker());
    CHECK(Plan(many, Markers()).empty());
    many.insert(many.begin() + 250, Marker());
    CHECK(Plan(many, Markers()) == Steps{ { Step::DeleteMarker, 250 } });
}
