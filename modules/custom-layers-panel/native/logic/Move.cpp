#include "Move.h"

#include <set>

namespace ipt::layers_panel {

namespace {

bool IsLayer(Kind kind) { return kind == Kind::Layer || kind == Kind::Sublayer; }

const Node* Find(const Rows& rows, int id) {
    const auto it = rows.find(id);
    return it == rows.end() ? nullptr : &it->second;
}

// The row and every row above it, up to the top level.
std::vector<int> Chain(int id, const Rows& rows) {
    std::vector<int> out;
    std::set<int> seen;
    while (id != 0 && seen.insert(id).second) {
        out.push_back(id);
        const Node* n = Find(rows, id);
        if (!n) break;
        id = n->parent;
    }
    return out;
}

} // namespace

std::optional<Place> PlaceNamed(const std::string& name) {
    if (name == "above") return Place::Above;
    if (name == "below") return Place::Below;
    if (name == "into") return Place::Into;
    return std::nullopt;
}

std::vector<int> TopMost(const std::vector<int>& ids, const Rows& rows) {
    const std::set<int> asked(ids.begin(), ids.end());
    std::vector<int> out;
    std::set<int> kept;
    for (const int id : ids) {
        if (kept.count(id)) continue;
        const std::vector<int> chain = Chain(id, rows);
        bool inside = false;
        for (std::size_t i = 1; i < chain.size(); ++i) {
            if (asked.count(chain[i])) inside = true;
        }
        if (!inside) {
            out.push_back(id);
            kept.insert(id);
        }
    }
    return out;
}

int Destination(int target, Place place, const Rows& rows) {
    if (place == Place::Into) return target;
    const Node* n = Find(rows, target);
    return n ? n->parent : 0;
}

std::optional<std::string> MoveProblem(const std::vector<int>& ids, int target, Place place, const Rows& rows) {
    if (ids.empty()) return "Nothing to move.";
    const Node* t = Find(rows, target);
    if (!t) return "That row is gone; load the tree again.";
    std::vector<const Node*> moved;
    for (const int id : ids) {
        const Node* n = Find(rows, id);
        if (!n) return "That row is gone; load the tree again.";
        if (id == target) return "A row cannot be dropped on itself.";
        moved.push_back(n);
    }
    if (place == Place::Into && !Opens(t->kind)) return "Only a layer or a group takes rows into it.";
    for (const Node* n : moved) {
        if (n->decorative) return "A PowerToys module keeps this layer where it is.";
        if (n->clip) return "A clipping path stays at the top of its group.";
    }
    const int dest = Destination(target, place, rows);
    const std::vector<int> destChain = Chain(dest, rows);
    const std::set<int> movedIds(ids.begin(), ids.end());
    for (const int up : destChain) {
        if (movedIds.count(up)) return "A row cannot go inside itself.";
    }
    for (const int up : destChain) {
        const Node* n = Find(rows, up);
        if (!n) continue;
        if (n->decorative) return "A PowerToys module keeps this layer as it is.";
        if (n->locked) return "That layer or group is locked.";
    }
    for (const Node* n : moved) {
        const std::vector<int> chain = Chain(n->parent, rows);
        for (const int up : chain) {
            const Node* p = Find(rows, up);
            if (p && p->locked) return "A row in a locked layer or group cannot move.";
        }
    }
    const Node* d = Find(rows, dest);
    for (const Node* n : moved) {
        if (dest == 0 && !IsLayer(n->kind)) return "Objects go inside a layer.";
        if (d && (d->kind == Kind::Group || d->kind == Kind::ClipGroup) && IsLayer(n->kind)) return "A layer cannot go inside a group.";
    }
    if (d && d->kind == Kind::Compound) return "Nothing goes into a compound path.";
    if (place == Place::Above && t->clip) return "A clipping path stays at the top of its group.";
    return std::nullopt;
}

std::vector<Step> PlanMove(const std::vector<int>& topFirst, int target, Place place, int clipPath) {
    std::vector<Step> steps;
    if (place == Place::Above) {
        // Each above the target, in order: the first ends up on top.
        for (const int id : topFirst) steps.push_back({ id, Order::Above, target });
        return steps;
    }
    // Below the target, or at the top inside it (under its clipping path):
    // the last first, so the first ends up on top.
    for (auto it = topFirst.rbegin(); it != topFirst.rend(); ++it) {
        if (place == Place::Below) steps.push_back({ *it, Order::Below, target });
        else if (clipPath) steps.push_back({ *it, Order::Below, clipPath });
        else steps.push_back({ *it, Order::InsideOnTop, target });
    }
    return steps;
}

} // namespace ipt::layers_panel
