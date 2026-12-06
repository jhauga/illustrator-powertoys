// The panel menu's three switches at work in the document; logic/Keep.h has
// the rules. Drag-n-Copy Layer Moves Down: after an Alt-drag (Option-drag)
// copy on the canvas, each copy moves below its original. Group Keeps Top
// Layer Name: a new group takes its top object's name. Pathfinder Keeps
// Top Layer Name: a Pathfinder result takes the name of the top object it
// was made from, remembered from the selection before it, since those
// objects are gone once it is made. Each change joins the person's own
// undo step, so one Undo takes back both. They work whether the panel is
// open or not, while the module is on.
#pragma once

#include <ipt/Json.h>
#include <ipt/ModuleContext.h>

#include "logic/Tree.h"

#include "AIArt.h"
#include "AIGroup.h"
#include "AILayer.h"
#include "AIUndo.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ipt::layers_panel {

class Switches {
public:
    struct Suites {
        AIArtSuite* art = nullptr;
        AILayerSuite* layer = nullptr;
        AIGroupSuite* group = nullptr;
        AIUndoSuite* undo = nullptr;
    };
    void Init(const Suites& suites) { s_ = suites; }

    // From the module's notifiers: each notes what it needs and reads the
    // document at the next turn of the event loop, never in the notifier.
    void AfterDragCopy(ModuleContext& ctx, const Notice& n);
    void AfterGroup(ModuleContext& ctx, const Notice& n);
    void SelectionChanged(ModuleContext& ctx, const Notice& n);

    // The module going off or on: nothing remembered.
    void Reset();

    // For scenarios: what each switch has done.
    Json StateJson() const;

private:
    struct Seen {
        bool valid = false;
        DocId document = kNoDocument;
        std::vector<AIArtHandle> objects; // selected, top first
        bool group = false;               // the one object selected was a group
        std::optional<std::string> top;   // the name a result would take
        int past = 0;                     // undo steps then
    };

    bool Ready() const { return s_.art && s_.layer; }
    bool IsLayerGroup(AIArtHandle art) const;
    Kind KindOf(AIArtHandle art) const;
    std::string NameOf(AIArtHandle art, bool* own) const;
    // The objects selected, top first: a fully selected group as one, the
    // objects selected inside one that is partly selected; every layer and
    // sublayer looked into, since their own selection bits can be stale.
    std::vector<AIArtHandle> SelectedObjects(ModuleContext& ctx) const;
    void Selected(AIArtHandle container, std::vector<AIArtHandle>& out) const;
    // Each copy and its original, in every layer and group holding a copy.
    void CopiesIn(AIArtHandle container, std::vector<std::pair<AIArtHandle, AIArtHandle>>& moves) const;

    void MoveCopies(ModuleContext& ctx);
    void NameGroup(ModuleContext& ctx);
    void Evaluate(ModuleContext& ctx);
    void Kept(const std::string& what, const std::string& name, int count);

    Suites s_;
    Seen seen_;
    bool pending_ = false;   // a read of the selection is on its way
    bool undoing_ = false;   // an Undo or Redo since the last read
    int copiesMoved_ = 0;
    int groupsNamed_ = 0;
    int resultsNamed_ = 0;
    Json last_ = nullptr;
};

} // namespace ipt::layers_panel
