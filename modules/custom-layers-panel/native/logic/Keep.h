// The panel menu's three switches without the SDK: an Alt-drag copy moved
// below its original (Drag-n-Copy Layer Moves Down), and a Pathfinder
// result or a new group named after the top object it was made from
// (Pathfinder Keeps Top Layer Name, Group Keeps Top Layer Name).
#pragma once

#include "Tree.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ipt::layers_panel {

// One child of a layer or group, top first, after an Alt-drag copy: a copy
// (the copies are selected, their originals not) and what it is, which a
// copy shares with its original (Key).
struct Sibling {
    bool copy = false;
    std::string key;
};

// What a copy shares with its original: its kind and its name as shown.
std::string Key(Kind kind, const std::string& name);

// Each copy with its original: the first object below it with the same
// key that is no copy and no other copy's original. Illustrator puts a copy
// right above its original; this finds the original wherever below it is.
// Pairs of indexes, copy first, top first.
std::vector<std::pair<std::size_t, std::size_t>> PairCopies(const std::vector<Sibling>& siblings);

// An object's name, and whether it is its own (not the default for its kind).
struct Name {
    std::string text;
    bool own = false;
};

// The name a new group or a Pathfinder result takes: the top object's, or
// the first below it with a name of its own when it has none; nullopt when
// none has one, so the result keeps Illustrator's.
std::optional<std::string> TopName(const std::vector<Name>& names);

// A change of the selection, for Pathfinder: what was selected when it was
// last read, and what is now.
struct SelectionChange {
    std::size_t before = 0;     // objects selected then
    bool beforeGroup = false;   // the one object then was a group
    bool beforeGone = false;    // every one of them is gone from the document
    std::size_t now = 0;        // objects selected now
    Kind kind = Kind::Other;    // the one selected now
    bool unnamed = false;       // it has no name of its own
    int pastBefore = 0;         // undo steps then
    int pastNow = 0;            // and now
    int futureNow = 0;          // redo steps now
    bool undoing = false;       // an Undo or Redo came between
};

// Whether a change is a Pathfinder result: two objects or more, or one
// group, selected and all gone; one new object selected, a path, compound
// path or group with no name of its own; and a new undo step, not an Undo or
// Redo. The Pathfinder panel's buttons send no notice of their own, so this
// is what they leave. Other commands that make one shape of several, such
// as Object > Path > Join, leave the same.
bool IsPathfinderResult(const SelectionChange& c);

} // namespace ipt::layers_panel
