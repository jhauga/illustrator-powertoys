// The Custom Layers Panel's tree without the SDK: what one row says, what
// the panel holds, and what changed between two walks. The module walks the
// document (the top-level layers, and the children of every row the panel
// has open, a page at a time); this turns two walks into the smallest
// message that brings the panel up to date.
#pragma once

#include <ipt/Json.h>

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace ipt::layers_panel {

// layer, sublayer, group, clipGroup, compound, path, text, placed, raster,
// symbol, mesh, plugin, other.
enum class Kind { Layer, Sublayer, Group, ClipGroup, Compound, Path, Text, Placed, Raster, Symbol, Mesh, Plugin, Other };
const char* KindName(Kind kind);

// The name the native panel shows for an object with none of its own.
const char* DefaultName(Kind kind);

// Whether the panel offers to open it: compound paths and symbols show no
// children, as in the native panel.
bool Opens(Kind kind);

struct Node {
    int id = 0;     // session-scoped, from the module's handle map
    int parent = 0; // 0 for a top-level layer
    Kind kind = Kind::Other;
    std::string name;
    int depth = 0;
    bool visible = true;
    bool locked = false;
    bool templ = false;    // a template layer
    bool printable = true; // false for a non-printing layer
    bool clip = false;     // a clipping path
    bool decorative = false; // a layer a module adds for itself: its module's to change
    bool unnamed = false;    // an object showing its default name, having none of its own
    std::string layerColor; // "#RRGGBB", for layers and sublayers
    int childCount = 0;

    bool operator==(const Node& o) const;
    bool operator!=(const Node& o) const { return !(*this == o); }
};

Json ToJson(const Node& n);

// "#RRGGBB" from Illustrator's 16-bit channels.
std::string Hex(std::uint16_t red, std::uint16_t green, std::uint16_t blue);

// What the panel holds after a walk: the top level (parent 0) and every open
// row, each with the children shown, in order, and how many there are in
// all; and every row shown.
struct Snapshot {
    std::map<int, std::vector<int>> children;
    std::map<int, int> totals;
    std::unordered_map<int, Node> nodes;
};

struct Delta {
    std::vector<Node> upsert;          // new rows, and rows whose fields changed
    std::vector<int> remove;           // rows no longer shown
    std::vector<int> lists;            // parents whose shown children or total changed
    bool reset = false;                // larger than sending everything again
    bool Empty() const { return !reset && upsert.empty() && remove.empty() && lists.empty(); }
};

Delta Diff(const Snapshot& before, const Snapshot& after);

// {"version", "upsert": [...], "remove": [...], "lists": [{"parent", "ids", "total"}]}
Json DeltaJson(const Delta& d, const Snapshot& after, int version);

// A page of a parent's children as the panel asks for one.
Json PageJson(const Snapshot& s, int parent, int offset);

} // namespace ipt::layers_panel
