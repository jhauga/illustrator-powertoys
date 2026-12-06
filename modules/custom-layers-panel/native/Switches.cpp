#include "Switches.h"

#include "logic/Keep.h"

#include "IAIUnicodeString.h"

#include <utility>

namespace ipt::layers_panel {

namespace {

bool On(ModuleContext& ctx, const char* key) { return ctx.Settings().Get<bool>(key, false); }

} // namespace

// --- Notices ---------------------------------------------------------------------

void Switches::AfterDragCopy(ModuleContext& ctx, const Notice& n) {
    if (n.duringUndo || !On(ctx, "dragCopyMovesDown")) return;
    ctx.Tasks().Soon(0, [this, &ctx] { MoveCopies(ctx); });
}

void Switches::AfterGroup(ModuleContext& ctx, const Notice& n) {
    if (n.duringUndo || !On(ctx, "groupKeepsTopName")) return;
    ctx.Tasks().Soon(0, [this, &ctx] { NameGroup(ctx); });
}

void Switches::SelectionChanged(ModuleContext& ctx, const Notice& n) {
    if (n.duringUndo) undoing_ = true;
    if (!On(ctx, "pathfinderKeepsTopName")) {
        seen_ = Seen{};
        return;
    }
    if (pending_) return;
    pending_ = true;
    ctx.Tasks().Soon(0, [this, &ctx] { Evaluate(ctx); });
}

void Switches::Reset() {
    seen_ = Seen{};
    pending_ = false;
    undoing_ = false;
}

Json Switches::StateJson() const {
    return Json{ { "copiesMoved", copiesMoved_ }, { "groupsNamed", groupsNamed_ }, { "resultsNamed", resultsNamed_ },
                 { "last", last_ }, { "remembered", seen_.valid ? Json(seen_.objects.size()) : Json(nullptr) },
                 { "rememberedName", seen_.top ? Json(*seen_.top) : Json(nullptr) } };
}

void Switches::Kept(const std::string& what, const std::string& name, int count) {
    last_ = Json{ { "what", what }, { "name", name }, { "count", count } };
}

// --- Reading --------------------------------------------------------------------------

bool Switches::IsLayerGroup(AIArtHandle art) const {
    ASBoolean is = false;
    return s_.art->IsArtLayerGroup(art, &is) == kNoErr && is;
}

Kind Switches::KindOf(AIArtHandle art) const {
    if (IsLayerGroup(art)) return Kind::Sublayer;
    short type = kUnknownArt;
    s_.art->GetArtType(art, &type);
    switch (type) {
    case kGroupArt: {
        AIBoolean clipped = false;
        if (s_.group && s_.group->GetGroupClipped(art, &clipped) == kNoErr && clipped) return Kind::ClipGroup;
        return Kind::Group;
    }
    case kPathArt: return Kind::Path;
    case kCompoundPathArt: return Kind::Compound;
    case kTextFrameArt: return Kind::Text;
    case kPlacedArt: return Kind::Placed;
    case kRasterArt: return Kind::Raster;
    case kSymbolArt: return Kind::Symbol;
    case kMeshArt: return Kind::Mesh;
    case kPluginArt: return Kind::Plugin;
    default: return Kind::Other;
    }
}

std::string Switches::NameOf(AIArtHandle art, bool* own) const {
    ai::UnicodeString name;
    ASBoolean isDefault = true;
    std::string text;
    if (s_.art->GetArtName(art, name, &isDefault) == kNoErr) text = name.as_UTF8();
    if (own) *own = !isDefault && !text.empty();
    return text;
}

void Switches::Selected(AIArtHandle container, std::vector<AIArtHandle>& out) const {
    AIArtHandle child = nullptr;
    if (s_.art->GetArtFirstChild(container, &child) != kNoErr) return;
    while (child) {
        if (IsLayerGroup(child)) {
            Selected(child, out);
        } else {
            ai::int32 attr = 0;
            s_.art->GetArtUserAttr(child, kArtSelected | kArtFullySelected, &attr);
            if (attr & kArtSelected) {
                short type = kUnknownArt;
                s_.art->GetArtType(child, &type);
                if (type == kGroupArt && !(attr & kArtFullySelected)) Selected(child, out);
                else out.push_back(child);
            }
        }
        AIArtHandle next = nullptr;
        if (s_.art->GetArtSibling(child, &next) != kNoErr) break;
        child = next;
    }
}

std::vector<AIArtHandle> Switches::SelectedObjects(ModuleContext& ctx) const {
    std::vector<AIArtHandle> out;
    if (!Ready() || !ctx.Docs().HasActive()) return out;
    ai::int32 count = 0;
    s_.layer->CountLayers(&count);
    for (ai::int32 i = 0; i < count; ++i) {
        AILayerHandle layer = nullptr;
        AIArtHandle group = nullptr;
        if (s_.layer->GetNthLayer(i, &layer) != kNoErr || !layer || s_.art->GetFirstArtOfLayer(layer, &group) != kNoErr || !group) {
            continue;
        }
        Selected(group, out);
    }
    return out;
}

// --- Drag-n-Copy Layer Moves Down ---------------------------------------------------

void Switches::CopiesIn(AIArtHandle container, std::vector<std::pair<AIArtHandle, AIArtHandle>>& moves) const {
    std::vector<AIArtHandle> kids;
    std::vector<bool> copies;
    bool any = false;
    AIArtHandle child = nullptr;
    if (s_.art->GetArtFirstChild(container, &child) != kNoErr) return;
    while (child) {
        bool copy = false;
        if (IsLayerGroup(child)) {
            CopiesIn(child, moves);
        } else {
            ai::int32 attr = 0;
            s_.art->GetArtUserAttr(child, kArtSelected | kArtFullySelected, &attr);
            if (attr & kArtSelected) {
                short type = kUnknownArt;
                s_.art->GetArtType(child, &type);
                if (type == kGroupArt && !(attr & kArtFullySelected)) CopiesIn(child, moves); // copies inside it
                else copy = true;
            }
        }
        kids.push_back(child);
        copies.push_back(copy);
        any = any || copy;
        AIArtHandle next = nullptr;
        if (s_.art->GetArtSibling(child, &next) != kNoErr) break;
        child = next;
    }
    if (!any) return;
    std::vector<Sibling> siblings;
    siblings.reserve(kids.size());
    for (std::size_t i = 0; i < kids.size(); ++i) siblings.push_back({ copies[i], Key(KindOf(kids[i]), NameOf(kids[i], nullptr)) });
    for (const auto& [copy, original] : PairCopies(siblings)) moves.emplace_back(kids[copy], kids[original]);
}

void Switches::MoveCopies(ModuleContext& ctx) {
    if (!Ready() || !ctx.Docs().HasActive() || !On(ctx, "dragCopyMovesDown")) return;
    std::vector<std::pair<AIArtHandle, AIArtHandle>> moves;
    ai::int32 count = 0;
    s_.layer->CountLayers(&count);
    for (ai::int32 i = 0; i < count; ++i) {
        AILayerHandle layer = nullptr;
        AIArtHandle group = nullptr;
        if (s_.layer->GetNthLayer(i, &layer) == kNoErr && layer && s_.art->GetFirstArtOfLayer(layer, &group) == kNoErr && group) {
            CopiesIn(group, moves);
        }
    }
    if (moves.empty()) return;
    int moved = 0;
    ctx.Edits().Run("PowerToys: Copy Below", [&] {
        for (const auto& [copy, original] : moves) {
            if (s_.art->ReorderArt(copy, kPlaceBelow, original) == kNoErr) ++moved;
        }
    }, UndoMode::MergeWithUser);
    copiesMoved_ += moved;
    Kept("dragCopy", "", moved);
}

// --- Group Keeps Top Layer Name -----------------------------------------------------

void Switches::NameGroup(ModuleContext& ctx) {
    if (!Ready() || !On(ctx, "groupKeepsTopName")) return;
    const std::vector<AIArtHandle> selected = SelectedObjects(ctx);
    if (selected.size() != 1 || KindOf(selected[0]) != Kind::Group) return;
    bool own = false;
    NameOf(selected[0], &own);
    if (own) return;
    std::vector<Name> names;
    AIArtHandle child = nullptr;
    s_.art->GetArtFirstChild(selected[0], &child);
    while (child) {
        Name n;
        n.text = NameOf(child, &n.own);
        names.push_back(n);
        if (n.own) break; // the first with a name of its own is the one
        AIArtHandle next = nullptr;
        if (s_.art->GetArtSibling(child, &next) != kNoErr) break;
        child = next;
    }
    const auto top = TopName(names);
    if (!top) return;
    AIErr error = kNoErr;
    ctx.Edits().Run("PowerToys: Keep Name", [&] {
        error = s_.art->SetArtName(selected[0], ai::UnicodeString::FromUTF8(*top));
    }, UndoMode::MergeWithUser);
    if (error == kNoErr) {
        ++groupsNamed_;
        Kept("group", *top, 1);
    }
}

// --- Pathfinder Keeps Top Layer Name -------------------------------------------------

void Switches::Evaluate(ModuleContext& ctx) {
    pending_ = false;
    const bool undoing = undoing_;
    undoing_ = false;
    if (!Ready() || !On(ctx, "pathfinderKeepsTopName") || !ctx.Docs().HasActive()) {
        seen_ = Seen{};
        return;
    }
    const DocId document = ctx.Docs().Active();
    std::vector<AIArtHandle> now = SelectedObjects(ctx);
    ai::int32 past = 0, future = 0;
    if (s_.undo) s_.undo->CountTransactions(&past, &future);

    if (seen_.valid && seen_.document == document && seen_.top && !seen_.objects.empty()) {
        SelectionChange c;
        c.before = seen_.objects.size();
        c.beforeGroup = seen_.group;
        c.beforeGone = true;
        for (const AIArtHandle a : seen_.objects) {
            if (s_.art->ValidArt(a, true)) {
                c.beforeGone = false;
                break;
            }
        }
        c.now = now.size();
        if (now.size() == 1) {
            bool own = false;
            NameOf(now[0], &own);
            c.kind = KindOf(now[0]);
            c.unnamed = !own;
        }
        c.pastBefore = seen_.past;
        c.pastNow = past;
        c.futureNow = future;
        c.undoing = undoing;
        if (IsPathfinderResult(c)) {
            const std::string name = *seen_.top;
            AIErr error = kNoErr;
            ctx.Edits().Run("PowerToys: Keep Name", [&] {
                error = s_.art->SetArtName(now[0], ai::UnicodeString::FromUTF8(name));
            }, UndoMode::MergeWithUser);
            if (error == kNoErr) {
                ++resultsNamed_;
                Kept("pathfinder", name, 1);
            }
        }
    }

    // What a Pathfinder made from this selection would be named: names read
    // top first until one is an object's own.
    std::vector<Name> names;
    for (const AIArtHandle a : now) {
        Name n;
        n.text = NameOf(a, &n.own);
        names.push_back(n);
        if (n.own) break;
    }
    seen_.valid = true;
    seen_.document = document;
    seen_.group = now.size() == 1 && KindOf(now[0]) == Kind::Group;
    seen_.objects = std::move(now);
    seen_.top = TopName(names);
    seen_.past = past;
}

} // namespace ipt::layers_panel
