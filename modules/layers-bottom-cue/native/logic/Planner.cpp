#include "Planner.h"

#include <algorithm>

namespace ipt::bottom_cue {
namespace {

int HexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Which layers are which: markers without art stay markers, the rest are
// the person's (a marker holding art is adopted first).
struct Sorted {
    std::vector<int> adopted;
    std::vector<int> markers;
    std::vector<int> ordinary;
};

Sorted Sort(const std::vector<Layer>& layers) {
    Sorted s;
    for (int i = 0; i < static_cast<int>(layers.size()); ++i) {
        const Layer& l = layers[static_cast<size_t>(i)];
        if (l.marker && l.hasArt) s.adopted.push_back(i);
        if (l.marker && !l.hasArt) s.markers.push_back(i);
        else s.ordinary.push_back(i);
    }
    return s;
}

bool AnyCurrent(const std::vector<Layer>& layers, const std::vector<int>& which) {
    return std::any_of(which.begin(), which.end(), [&](int i) { return layers[static_cast<size_t>(i)].current; });
}

void Add(std::vector<Action>& out, Step step, int layer = -1) { out.push_back(Action{ step, layer }); }

} // namespace

std::optional<Rgb> ParseHex(const std::string& hex) {
    if (hex.size() != 7 || hex[0] != '#') return std::nullopt;
    int v[6];
    for (int i = 0; i < 6; ++i) {
        v[i] = HexDigit(hex[static_cast<size_t>(i + 1)]);
        if (v[i] < 0) return std::nullopt;
    }
    const auto channel = [&](int at) { return static_cast<std::uint16_t>((v[at] * 16 + v[at + 1]) * 257); };
    return Rgb{ channel(0), channel(2), channel(4) };
}

std::vector<Action> Plan(const std::vector<Layer>& layers, const Options& options) {
    std::vector<Action> out;
    Sorted s = Sort(layers);
    for (int i : s.adopted) Add(out, Step::Adopt, i);

    if (options.mode == Mode::EndMarker) {
        for (int i : s.ordinary) {
            if (layers[static_cast<size_t>(i)].recolored) Add(out, Step::RestoreColor, i);
        }
        const int keep = s.markers.empty() ? -1 : s.markers.back(); // the bottom one, when two documents merged
        for (int m : s.markers) {
            if (m != keep) Add(out, Step::DeleteMarker, m);
        }
        const bool markerCurrent = AnyCurrent(layers, s.markers);
        if (s.ordinary.empty()) Add(out, Step::CreateLayer); // a document of only a locked, hidden layer cannot be drawn in
        if (keep < 0) {
            Add(out, Step::CreateMarker);
        } else {
            if (!s.ordinary.empty() && s.ordinary.back() > keep) Add(out, Step::MoveMarkerLast, keep);
            const Layer& m = layers[static_cast<size_t>(keep)];
            if (m.visible || m.editable || m.printable || m.title != options.markerName || !(m.color == kMarkerColor)) {
                Add(out, Step::FixMarker, keep);
            }
        }
        if (markerCurrent && !s.ordinary.empty()) Add(out, Step::MakeCurrent, s.ordinary.back());
        return out;
    }

    // Bottom Highlight: no markers; the bottom layer in the highlight color.
    if (s.ordinary.empty() && !s.markers.empty()) {
        const int last = s.markers.back();
        s.markers.pop_back();
        Add(out, Step::Adopt, last); // the document keeps a layer to draw in
        s.ordinary.push_back(last);
    }
    for (int m : s.markers) Add(out, Step::DeleteMarker, m);
    if (s.ordinary.empty()) return out;
    const int bottom = s.ordinary.back();
    for (int i : s.ordinary) {
        if (i != bottom && layers[static_cast<size_t>(i)].recolored) Add(out, Step::RestoreColor, i);
    }
    const Layer& b = layers[static_cast<size_t>(bottom)];
    const bool adoptedNow = b.marker; // just adopted: its color is the marker's gray, its own now
    if (adoptedNow || !b.recolored || !(b.color == options.highlight)) Add(out, Step::Highlight, bottom);
    if (AnyCurrent(layers, s.markers)) Add(out, Step::MakeCurrent, bottom);
    return out;
}

std::vector<Action> PlanClear(const std::vector<Layer>& layers) {
    std::vector<Action> out;
    Sorted s = Sort(layers);
    for (int i : s.adopted) Add(out, Step::Adopt, i);
    if (s.ordinary.empty() && !s.markers.empty()) {
        const int last = s.markers.back();
        s.markers.pop_back();
        Add(out, Step::Adopt, last);
        s.ordinary.push_back(last);
    }
    for (int m : s.markers) Add(out, Step::DeleteMarker, m);
    for (int i : s.ordinary) {
        if (layers[static_cast<size_t>(i)].recolored) Add(out, Step::RestoreColor, i);
    }
    if (AnyCurrent(layers, s.markers)) Add(out, Step::MakeCurrent, s.ordinary.back());
    return out;
}

const char* StepName(Step step) {
    switch (step) {
    case Step::Adopt: return "adopt";
    case Step::RestoreColor: return "restoreColor";
    case Step::DeleteMarker: return "deleteMarker";
    case Step::CreateLayer: return "createLayer";
    case Step::CreateMarker: return "createMarker";
    case Step::MoveMarkerLast: return "moveMarkerLast";
    case Step::FixMarker: return "fixMarker";
    case Step::MakeCurrent: return "makeCurrent";
    case Step::Highlight: return "highlight";
    }
    return "";
}

} // namespace ipt::bottom_cue
