#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Keep.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using namespace ipt::layers_panel;

namespace {

using Pairs = std::vector<std::pair<std::size_t, std::size_t>>;

Sibling Copy(const std::string& name) { return { true, Key(Kind::Path, name) }; }
Sibling Orig(const std::string& name) { return { false, Key(Kind::Path, name) }; }

SelectionChange Unite() {
    SelectionChange c;
    c.before = 2;
    c.beforeGone = true;
    c.now = 1;
    c.kind = Kind::Path;
    c.unnamed = true;
    c.pastBefore = 4;
    c.pastNow = 5;
    return c;
}

} // namespace

TEST_CASE("an Alt-drag copy right above its original pairs with it", "[layers-panel][keep]") {
    // Leaf' Leaf Stem
    CHECK(PairCopies({ Copy("Leaf"), Orig("Leaf"), Orig("Stem") }) == Pairs{ { 0, 1 } });
    // Leaf' Leaf Stem' Stem: each with its own
    CHECK(PairCopies({ Copy("Leaf"), Orig("Leaf"), Copy("Stem"), Orig("Stem") }) == Pairs{ { 0, 1 }, { 2, 3 } });
}

TEST_CASE("copies above all their originals pair in order, by name and kind", "[layers-panel][keep]") {
    CHECK(PairCopies({ Copy("A"), Copy("B"), Orig("A"), Orig("B") }) == Pairs{ { 0, 2 }, { 1, 3 } });
    // The same name: the first copy takes the first original.
    CHECK(PairCopies({ Copy("<Path>"), Copy("<Path>"), Orig("<Path>"), Orig("<Path>") }) == Pairs{ { 0, 2 }, { 1, 3 } });
    // Another kind with the same name is not its original.
    CHECK(PairCopies({ Copy("A"), { false, Key(Kind::Group, "A") }, Orig("A") }) == Pairs{ { 0, 2 } });
}

TEST_CASE("a copy with nothing like it below stays where it is", "[layers-panel][keep]") {
    CHECK(PairCopies({ Orig("A"), Copy("A") }).empty());
    CHECK(PairCopies({ Copy("A"), Orig("B") }).empty());
    CHECK(PairCopies({}).empty());
    CHECK(PairCopies({ Copy("A"), Copy("A") }).empty()); // a copy is no original
}

TEST_CASE("the top name: the top object's own, or the first below it with one", "[layers-panel][keep]") {
    CHECK(TopName({ { "Leaf", true }, { "Stem", true } }) == "Leaf");
    CHECK(TopName({ { "<Path>", false }, { "Stem", true } }) == "Stem");
    CHECK_FALSE(TopName({ { "<Path>", false }, { "<Group>", false } }).has_value());
    CHECK_FALSE(TopName({ { "", true } }).has_value());
    CHECK_FALSE(TopName({}).has_value());
}

TEST_CASE("a Pathfinder result: the selected objects gone, one new unnamed shape", "[layers-panel][keep]") {
    CHECK(IsPathfinderResult(Unite()));
    for (const Kind kind : { Kind::Compound, Kind::Group }) {
        auto c = Unite();
        c.kind = kind;
        CHECK(IsPathfinderResult(c));
    }
    auto group = Unite();
    group.before = 1;
    group.beforeGroup = true;
    CHECK(IsPathfinderResult(group)); // Unite on one group of shapes
}

TEST_CASE("not a Pathfinder result", "[layers-panel][keep]") {
    auto c = Unite();
    c.beforeGone = false; // Group and Make Compound Path keep the objects
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.before = 1; // one path made into another, as Outline Stroke does
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.now = 2; // Outline Stroke of two paths
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.now = 0; // Cut, Delete
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.unnamed = false; // already named
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.kind = Kind::Raster; // Rasterize
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.kind = Kind::ClipGroup; // Make Clipping Mask
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.undoing = true;
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.futureNow = 1; // an Undo
    CHECK_FALSE(IsPathfinderResult(c));
    c = Unite();
    c.pastNow = c.pastBefore; // no new step
    CHECK_FALSE(IsPathfinderResult(c));
}
