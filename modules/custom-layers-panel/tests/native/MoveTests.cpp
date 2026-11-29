#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Move.h"

#include <string>
#include <vector>

using namespace ipt;
using namespace ipt::layers_panel;

namespace {

Node Row(int id, int parent, Kind kind, int depth = 0) {
    Node n;
    n.id = id;
    n.parent = parent;
    n.kind = kind;
    n.name = "row " + std::to_string(id);
    n.depth = depth;
    return n;
}

// Notes (1); Art (2) over Masked (3: clip path 4, ellipse 5), Ring (6, a
// compound path), Pair (7: 8, 9), Dot (10), Logo (11), and Sub (12, a
// sublayer) with Hint (13); Base (14) with Paper (15).
Rows Doc() {
    Rows r;
    for (const Node& n : { Row(1, 0, Kind::Layer), Row(2, 0, Kind::Layer), Row(3, 2, Kind::ClipGroup, 1), Row(4, 3, Kind::Path, 2),
                           Row(5, 3, Kind::Path, 2), Row(6, 2, Kind::Compound, 1), Row(7, 2, Kind::Group, 1), Row(8, 7, Kind::Path, 2),
                           Row(9, 7, Kind::Path, 2), Row(10, 2, Kind::Path, 1), Row(11, 2, Kind::Path, 1), Row(12, 2, Kind::Sublayer, 1),
                           Row(13, 12, Kind::Path, 2), Row(14, 0, Kind::Layer), Row(15, 14, Kind::Path, 1) }) {
        r[n.id] = n;
    }
    r[4].clip = true;
    return r;
}

} // namespace

TEST_CASE("places by name", "[layers-panel]") {
    CHECK(PlaceNamed("above") == Place::Above);
    CHECK(PlaceNamed("below") == Place::Below);
    CHECK(PlaceNamed("into") == Place::Into);
    CHECK_FALSE(PlaceNamed("onto").has_value());
}

TEST_CASE("rows inside another moved row move with it", "[layers-panel]") {
    const Rows r = Doc();
    CHECK(TopMost({ 7, 8, 10 }, r) == std::vector<int>{ 7, 10 });
    CHECK(TopMost({ 8, 7 }, r) == std::vector<int>{ 7 });
    CHECK(TopMost({ 2, 13, 14 }, r) == std::vector<int>{ 2, 14 });
    CHECK(TopMost({ 10, 10 }, r) == std::vector<int>{ 10 });
}

TEST_CASE("where rows land", "[layers-panel]") {
    const Rows r = Doc();
    CHECK(Destination(7, Place::Into, r) == 7);
    CHECK(Destination(7, Place::Above, r) == 2);
    CHECK(Destination(14, Place::Below, r) == 0);
}

TEST_CASE("moves the native panel makes", "[layers-panel]") {
    const Rows r = Doc();
    CHECK_FALSE(MoveProblem({ 11 }, 7, Place::Above, r).has_value());  // an object among its siblings
    CHECK_FALSE(MoveProblem({ 10 }, 7, Place::Into, r).has_value());   // into a group
    CHECK_FALSE(MoveProblem({ 10 }, 14, Place::Into, r).has_value());  // into another layer
    CHECK_FALSE(MoveProblem({ 10, 11 }, 15, Place::Below, r).has_value());
    CHECK_FALSE(MoveProblem({ 14 }, 1, Place::Above, r).has_value());  // a layer among layers
    CHECK_FALSE(MoveProblem({ 14 }, 2, Place::Into, r).has_value());   // a layer into a layer
    CHECK_FALSE(MoveProblem({ 12 }, 1, Place::Above, r).has_value());  // a sublayer out to the top
    CHECK_FALSE(MoveProblem({ 14 }, 10, Place::Below, r).has_value()); // a layer among objects
    CHECK_FALSE(MoveProblem({ 10 }, 3, Place::Into, r).has_value());   // into a clipping group
    CHECK_FALSE(MoveProblem({ 10 }, 4, Place::Below, r).has_value());  // under its clipping path
}

TEST_CASE("moves refused, each with its reason", "[layers-panel]") {
    Rows r = Doc();
    CHECK(MoveProblem({}, 7, Place::Above, r) == "Nothing to move.");
    CHECK(MoveProblem({ 10 }, 99, Place::Above, r) == "That row is gone; load the tree again.");
    CHECK(MoveProblem({ 10 }, 10, Place::Above, r) == "A row cannot be dropped on itself.");
    CHECK(MoveProblem({ 7 }, 8, Place::Above, r) == "A row cannot go inside itself.");
    CHECK(MoveProblem({ 2 }, 7, Place::Into, r) == "A row cannot go inside itself.");
    CHECK(MoveProblem({ 10 }, 11, Place::Into, r) == "Only a layer or a group takes rows into it.");
    CHECK(MoveProblem({ 10 }, 6, Place::Into, r) == "Only a layer or a group takes rows into it.");
    CHECK(MoveProblem({ 4 }, 10, Place::Above, r) == "A clipping path stays at the top of its group.");
    CHECK(MoveProblem({ 10 }, 4, Place::Above, r) == "A clipping path stays at the top of its group.");
    CHECK(MoveProblem({ 10 }, 1, Place::Above, r) == "Objects go inside a layer.");
    CHECK(MoveProblem({ 14 }, 7, Place::Into, r) == "A layer cannot go inside a group.");
    CHECK(MoveProblem({ 12 }, 8, Place::Below, r) == "A layer cannot go inside a group.");
    r[1].locked = true;
    CHECK(MoveProblem({ 10 }, 1, Place::Into, r) == "That layer or group is locked.");
    CHECK_FALSE(MoveProblem({ 1 }, 14, Place::Below, r).has_value()); // a locked layer itself moves
    r[1].locked = false;
    r[7].locked = true;
    CHECK(MoveProblem({ 8 }, 10, Place::Above, r) == "A row in a locked layer or group cannot move.");
    CHECK(MoveProblem({ 10 }, 8, Place::Above, r) == "That layer or group is locked.");
    r[7].locked = false;
    r[14].decorative = true;
    CHECK(MoveProblem({ 14 }, 1, Place::Above, r) == "A PowerToys module keeps this layer where it is.");
    CHECK(MoveProblem({ 10 }, 14, Place::Into, r) == "A PowerToys module keeps this layer as it is.");
    CHECK_FALSE(MoveProblem({ 1 }, 14, Place::Below, r).has_value()); // below it: its module puts it back last
}

TEST_CASE("the reorders keep the rows together, in their order", "[layers-panel]") {
    // Above Pair: each above it in turn leaves 10, 11, 7.
    CHECK(PlanMove({ 10, 11 }, 7, Place::Above) == std::vector<Step>{ { 10, Order::Above, 7 }, { 11, Order::Above, 7 } });
    // Below Paper: the last first leaves 15, 10, 11.
    CHECK(PlanMove({ 10, 11 }, 15, Place::Below) == std::vector<Step>{ { 11, Order::Below, 15 }, { 10, Order::Below, 15 } });
    // Into Base at its top: 10, 11, then what was there.
    CHECK(PlanMove({ 10, 11 }, 14, Place::Into) == std::vector<Step>{ { 11, Order::InsideOnTop, 14 }, { 10, Order::InsideOnTop, 14 } });
    // Into a clipping group: under its clipping path.
    CHECK(PlanMove({ 10 }, 3, Place::Into, 4) == std::vector<Step>{ { 10, Order::Below, 4 } });
}
