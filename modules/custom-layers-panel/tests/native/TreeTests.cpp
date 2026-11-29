#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Tree.h"

#include <string>

using namespace ipt;
using namespace ipt::layers_panel;

namespace {

Node Make(int id, int parent, Kind kind, std::string name, int depth = 0) {
    Node n;
    n.id = id;
    n.parent = parent;
    n.kind = kind;
    n.name = std::move(name);
    n.depth = depth;
    return n;
}

// Two layers, the first open with two paths.
Snapshot Base() {
    Snapshot s;
    s.nodes[1] = Make(1, 0, Kind::Layer, "Layer 2");
    s.nodes[1].childCount = 2;
    s.nodes[1].layerColor = "#4F80FF";
    s.nodes[2] = Make(2, 0, Kind::Layer, "Layer 1");
    s.nodes[3] = Make(3, 1, Kind::Path, "<Path>", 1);
    s.nodes[4] = Make(4, 1, Kind::Path, "Logo", 1);
    s.children[0] = { 1, 2 };
    s.totals[0] = 2;
    s.children[1] = { 3, 4 };
    s.totals[1] = 2;
    return s;
}

} // namespace

TEST_CASE("a row as JSON: the rare fields only when they say something", "[layers-panel]") {
    Node n = Make(7, 3, Kind::ClipGroup, "<Clip Group>", 2);
    n.childCount = 4;
    Json j = ToJson(n);
    CHECK(j["kind"] == "clipGroup");
    CHECK(j["childCount"] == 4);
    CHECK_FALSE(j.contains("template"));
    CHECK_FALSE(j.contains("printable"));
    CHECK_FALSE(j.contains("layerColor"));
    n.templ = true;
    n.printable = false;
    n.clip = true;
    n.layerColor = Hex(0x4F00, 0x8A00, 0xFFFF);
    j = ToJson(n);
    CHECK(j["template"] == true);
    CHECK(j["printable"] == false);
    CHECK(j["clip"] == true);
    CHECK(j["layerColor"] == "#4F8AFF");
}

TEST_CASE("kinds: names, defaults, and which open", "[layers-panel]") {
    CHECK(std::string(KindName(Kind::Compound)) == "compound");
    CHECK(std::string(DefaultName(Kind::Path)) == "<Path>");
    CHECK(std::string(DefaultName(Kind::ClipGroup)) == "<Clip Group>");
    CHECK(Opens(Kind::Layer));
    CHECK(Opens(Kind::Group));
    CHECK(Opens(Kind::ClipGroup));
    CHECK_FALSE(Opens(Kind::Compound)); // as the native panel: no children
    CHECK_FALSE(Opens(Kind::Symbol));
    CHECK_FALSE(Opens(Kind::Path));
}

TEST_CASE("no change, no delta", "[layers-panel]") {
    CHECK(Diff(Base(), Base()).Empty());
}

TEST_CASE("a rename is one upsert", "[layers-panel]") {
    Snapshot after = Base();
    after.nodes[4].name = "Logo Mark";
    const Delta d = Diff(Base(), after);
    REQUIRE(d.upsert.size() == 1);
    CHECK(d.upsert[0].id == 4);
    CHECK(d.remove.empty());
    CHECK(d.lists.empty());
    CHECK_FALSE(d.reset);
    const Json j = DeltaJson(d, after, 9);
    CHECK(j["version"] == 9);
    CHECK(j["upsert"][0]["name"] == "Logo Mark");
}

TEST_CASE("a new layer: the row and the top-level list", "[layers-panel]") {
    Snapshot after = Base();
    after.nodes[5] = Make(5, 0, Kind::Layer, "Layer 3");
    after.children[0] = { 5, 1, 2 };
    after.totals[0] = 3;
    const Delta d = Diff(Base(), after);
    REQUIRE(d.upsert.size() == 1);
    CHECK(d.upsert[0].id == 5);
    REQUIRE(d.lists.size() == 1);
    CHECK(d.lists[0] == 0);
    const Json j = DeltaJson(d, after, 1);
    CHECK(j["lists"][0]["ids"] == Json::array({ 5, 1, 2 }));
    CHECK(j["lists"][0]["total"] == 3);
}

TEST_CASE("a reorder changes only the list", "[layers-panel]") {
    Snapshot after = Base();
    after.children[1] = { 4, 3 };
    const Delta d = Diff(Base(), after);
    CHECK(d.upsert.empty());
    REQUIRE(d.lists.size() == 1);
    CHECK(d.lists[0] == 1);
}

TEST_CASE("a delete removes the row, the list and the parent's count", "[layers-panel]") {
    Snapshot after = Base();
    after.nodes.erase(3);
    after.children[1] = { 4 };
    after.totals[1] = 1;
    after.nodes[1].childCount = 1;
    const Delta d = Diff(Base(), after);
    CHECK(d.remove == std::vector<int>{ 3 });
    REQUIRE(d.upsert.size() == 1);
    CHECK(d.upsert[0].id == 1);
    CHECK(d.lists == std::vector<int>{ 1 });
}

TEST_CASE("a move between open rows: the row and both lists", "[layers-panel]") {
    Snapshot before = Base();
    before.children[2] = {};
    before.totals[2] = 0;
    Snapshot after = before;
    after.nodes[4].parent = 2;
    after.children[1] = { 3 };
    after.totals[1] = 1;
    after.children[2] = { 4 };
    after.totals[2] = 1;
    const Delta d = Diff(before, after);
    REQUIRE(d.upsert.size() == 1);
    CHECK(d.upsert[0].parent == 2);
    CHECK(d.lists == std::vector<int>{ 1, 2 });
}

TEST_CASE("only the total changing still updates the list (a Show more row)", "[layers-panel]") {
    Snapshot after = Base();
    after.totals[1] = 600; // more children than the page shows
    const Delta d = Diff(Base(), after);
    CHECK(d.lists == std::vector<int>{ 1 });
}

TEST_CASE("a delta touching most rows becomes a reset", "[layers-panel]") {
    Snapshot before, after;
    for (int i = 1; i <= 200; ++i) {
        before.nodes[i] = Make(i, 0, Kind::Layer, "Layer " + std::to_string(i));
        before.children[0].push_back(i);
    }
    before.totals[0] = 200;
    after = before;
    for (int i = 1; i <= 150; ++i) after.nodes[i].visible = false;
    CHECK(Diff(before, after).reset);
    Snapshot few = before;
    for (int i = 1; i <= 40; ++i) few.nodes[i].visible = false;
    CHECK_FALSE(Diff(before, few).reset); // a small document's change stays a delta
}

TEST_CASE("a page of children from an offset", "[layers-panel]") {
    const Snapshot s = Base();
    const Json all = PageJson(s, 1, 0);
    CHECK(all["total"] == 2);
    REQUIRE(all["nodes"].size() == 2);
    CHECK(all["nodes"][0]["id"] == 3);
    const Json rest = PageJson(s, 1, 1);
    REQUIRE(rest["nodes"].size() == 1);
    CHECK(rest["nodes"][0]["id"] == 4);
    CHECK(PageJson(s, 99, 0)["nodes"].empty());
}
