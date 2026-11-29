// Dragging rows in the Custom Layers Panel, without the SDK: which rows a
// drop moves, where they land, why a drop is refused, and the order of the
// SDK's reorders that put them there in the order they were shown.
#pragma once

#include "Tree.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace ipt::layers_panel {

// Above or below a row, beside it under the same parent; or into a layer
// or group, at its top.
enum class Place { Above, Below, Into };

// "above", "below" or "into"; nullopt for anything else.
std::optional<Place> PlaceNamed(const std::string& name);

// The rows the panel holds, by id, for each one's parent and state.
using Rows = std::unordered_map<int, Node>;

// The rows asked for, in the order given (the panel's, top first), without
// any that is inside another of them: it moves with that one.
std::vector<int> TopMost(const std::vector<int>& ids, const Rows& rows);

// The row the moved ones land in: the target for Into, its parent else (0
// for the top level).
int Destination(int target, Place place, const Rows& rows);

// Why the drop cannot be made, or nullopt. As the native panel: nothing
// moves into itself, a compound path or a locked layer or group, or out of
// a locked one; objects stay inside layers, and layers out of groups; a
// clipping path stays at the top of its group; and layers PowerToys
// modules keep are theirs.
std::optional<std::string> MoveProblem(const std::vector<int>& ids, int target, Place place, const Rows& rows);

// One of the SDK's reorders: put a row above or below another, or inside
// one at its top.
enum class Order { Above, Below, InsideOnTop };
struct Step {
    int id = 0;
    Order order = Order::Above;
    int prep = 0;
    bool operator==(const Step& o) const { return id == o.id && order == o.order && prep == o.prep; }
};

// The reorders, in order, that leave the rows (top first, as TopMost gives
// them) together at the drop, in the same order. clipPath: for Into a
// clipping group, its clipping path, which the rows go under; 0 otherwise.
std::vector<Step> PlanMove(const std::vector<int>& topFirst, int target, Place place, int clipPath = 0);

} // namespace ipt::layers_panel
