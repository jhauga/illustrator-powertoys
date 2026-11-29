// Layers Bottom Cue's rules without the SDK: a document's top-level layers
// in, the edits that make its bottom obvious out. The host side reads the
// layers, asks for a plan, and carries it out step by step, by the layers'
// positions in the list it read.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ipt::bottom_cue {

enum class Mode { EndMarker, BottomHighlight };

// A layer color, 16 bits a channel as Illustrator keeps them.
struct Rgb {
    std::uint16_t r = 0, g = 0, b = 0;
    bool operator==(const Rgb&) const = default;
};

// "#FF00FF" to 16-bit channels (0xFF becomes 0xFFFF); nothing when not a hex color.
std::optional<Rgb> ParseHex(const std::string& hex);

// The marker's own layer color: a mid gray.
inline constexpr Rgb kMarkerColor{ 0x8080, 0x8080, 0x8080 };

// One top-level layer, from the top of the list (index 0) down.
struct Layer {
    bool marker = false;    // our end marker (a decorative layer of this module)
    bool hasArt = false;
    bool visible = true;
    bool editable = true;   // not locked
    bool printable = true;
    bool current = false;   // the layer new art goes into
    bool recolored = false; // given the highlight color by this module
    std::string title;
    Rgb color;
};

enum class Step {
    Adopt,          // a marker holding art becomes an ordinary layer: untagged, shown, unlocked
    RestoreColor,   // the layer's own color back
    DeleteMarker,
    CreateLayer,    // an ordinary "Layer 1" at the top, made current: never only a marker
    CreateMarker,   // at the bottom
    MoveMarkerLast, // by its layer group (S6: never delete and re-insert)
    FixMarker,      // hidden, locked, not printing, its name and gray color
    MakeCurrent,    // layer becomes current (a marker must never be)
    Highlight,      // the highlight color on the bottom layer
};

struct Action {
    Step step;
    int layer = -1; // index in the list read; -1 for a layer the plan creates
    bool operator==(const Action&) const = default;
};

struct Options {
    Mode mode = Mode::EndMarker;
    std::string markerName;
    Rgb highlight{ 0xFFFF, 0x0000, 0xFFFF };
};

// What makes the document match the mode, in the order to carry it out.
// Empty when it already does.
std::vector<Action> Plan(const std::vector<Layer>& layers, const Options& options);

// What takes every trace of the module away: markers removed (adopted when
// they hold art or are the only layer), colors put back.
std::vector<Action> PlanClear(const std::vector<Layer>& layers);

const char* StepName(Step step);

} // namespace ipt::bottom_cue
