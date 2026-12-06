// Custom Layers Panel: a Layers panel in HTML, where the module owns the
// data and the panel only draws it and asks. Phase A: the tree; phase B:
// each row's eye, lock and name; phase C: the selection, both ways; phase
// D: dragging rows to a new place.
//
// The panel gets the top-level layers first, and the children of a row only
// when it opens one, a page at a time. Ids are session-scoped integers from
// a handle map (persistent UIDs would edit the document); a handle that is
// no longer valid answers "stale". Notifiers only mark the tree stale: it is
// walked again in a debounced task (never inside a notifier), and only
// what changed in what the panel shows is sent.
//
// An edit the panel asks for runs at the next turn of the event loop, in an
// app context of its own, so it is one undo step with its own name, as a
// posted edit is (S6); the walk after it sends the change at once.
//
// The selection is sent apart from the rows: the ids of the rows the panel
// holds that are selected, and of those holding something selected, read
// from each row's own selection bits (a layer's from those of the art on
// it), so a thousand selected objects are a thousand ids rather than a
// thousand changed rows. A click in the panel
// selects through a silent edit: as Illustrator's own selection changes,
// it is no undo step.
//
// A drop moves the rows with the SDK's ReorderArt, layers too (on their
// groups, as S6 found), one at a time in an order that leaves them together
// as they were shown; one undo step for the lot.
//
// The panel is a web page, and Chromium keeps Ctrl+C, Ctrl+X, Ctrl+V and
// Ctrl+A for its own editing: pressed while the panel has the focus, they
// never reached Illustrator, so a row clicked and copied was not copied.
// The page sends those four here, and the core runs Illustrator's Copy,
// Cut, Paste or Select All itself, after any selection the panel asked for.
//
// Power Rename works out every new name in the panel, where it shows them
// as you type; they come here together and are given in one undo step.
//
// The three switches in the panel's menu work in the document whether the
// panel is open or not: Switches.h.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Actions.h"
#include "logic/Move.h"
#include "logic/Selection.h"
#include "logic/Tree.h"
#include "Switches.h"

#include "AIArt.h"
#include "AICommandManager.h"
#include "AIGroup.h"
#include "AILayer.h"
#include "AIMatchingArt.h"
#include "AIMenu.h"
#include "AIMenuCommandNotifiers.h"
#include "AIUndo.h"
#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

namespace lp = ipt::layers_panel;
using ipt::Json;

constexpr const char* kWindow = "layers"; // its ui.extensions id
constexpr int kCoalesceMs = 50;

double NowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

template <typename T>
T* Acquire(ipt::ModuleContext& ctx, const char* name, int version) {
    return static_cast<T*>(const_cast<void*>(ctx.Host().Suite(name, version)));
}

class CustomLayersPanelModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        layer_ = Acquire<AILayerSuite>(ctx, kAILayerSuite, kAILayerSuiteVersion);
        art_ = Acquire<AIArtSuite>(ctx, kAIArtSuite, kAIArtSuiteVersion);
        group_ = Acquire<AIGroupSuite>(ctx, kAIGroupSuite, kAIGroupSuiteVersion);
        undo_ = Acquire<AIUndoSuite>(ctx, kAIUndoSuite, kAIUndoSuiteVersion);
        match_ = Acquire<AIMatchingArtSuite>(ctx, kAIMatchingArtSuite, kAIMatchingArtSuiteVersion);
        menu_ = Acquire<AIMenuSuite>(ctx, kAIMenuSuite, kAIMenuSuiteVersion);
        command_ = Acquire<AICommandManagerSuite>(ctx, kAICommandManagerSuite, kAICommandManagerSuiteVersion);
        switches_.Init({ art_, layer_, group_, undo_ });

        for (const char* name : { ipt::notifiers::ArtPropertiesChanged, ipt::notifiers::LayerListChanged, ipt::notifiers::LayerSet,
                                  ipt::notifiers::LayerOptions, ipt::notifiers::LayerDeletion, ipt::notifiers::DocumentChanged,
                                  ipt::notifiers::DocumentOpened, ipt::notifiers::DocumentNew, ipt::notifiers::DocumentClosed }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx, name](const ipt::Notice&) { Schedule(ctx, name); });
        }
        // The selection alone: read again, the rows not walked; and what a
        // Pathfinder result would be named.
        ctx.Notifiers().Subscribe(ipt::notifiers::ArtSelectionChanged, [this, &ctx](const ipt::Notice& n) {
            Schedule(ctx, ipt::notifiers::ArtSelectionChanged, false);
            switches_.SelectionChanged(ctx, n);
        });
        ctx.Notifiers().Subscribe(kAIAfterAltOptionDragCopyCommandPostNotifierStr,
                                  [this, &ctx](const ipt::Notice& n) { switches_.AfterDragCopy(ctx, n); });
        ctx.Notifiers().Subscribe(kAIGroupCommandPostNotifierStr, [this, &ctx](const ipt::Notice& n) { switches_.AfterGroup(ctx, n); });

        ctx.Menus().Add({ .id = "custom-layers-panel.open",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Layers (PowerToys)",
                          .run = [&ctx] {
                              std::string error;
                              if (!ctx.Bridge().OpenWindow(kWindow, &error)) ctx.Log().Error("the panel did not open: " + error);
                          } });

        auto& b = ctx.Bridge();
        b.Handle("custom-layers-panel.tree", [this, &ctx](const Json&) { return Tree(ctx); }, Json::object(), { .bulk = true });
        b.Handle("custom-layers-panel.children", [this, &ctx](const Json& p) {
            return Children(ctx, p.at("id").get<int>(), p.value("offset", 0));
        }, Json{ { "id", "integer" }, { "offset?", "integer" } }, { .bulk = true });
        b.Handle("custom-layers-panel.collapse", [this, &ctx](const Json& p) {
            Collapse(ctx, p.at("id").get<int>());
            return Json{ { "collapsed", true } };
        }, Json{ { "id", "integer" } });
        b.Handle("custom-layers-panel.state", [this, &ctx](const Json&) { return StateJson(ctx); });
        // The eye or the lock: a row to a value ({what: "locked", value: true}
        // locks it), or (others) the Alt-click.
        b.Handle("custom-layers-panel.set", [this, &ctx](const Json& p) {
            const auto column = lp::ColumnNamed(p.at("what").get<std::string>());
            if (!column) throw ipt::MethodError("invalid", "what is visible or locked.", "what");
            const bool others = p.value("others", false);
            if (!others && !p.contains("value")) throw ipt::MethodError("invalid", "A value, or others.", "value");
            return Set(ctx, p.at("id").get<int>(), *column, p.value("value", true), others);
        }, Json{ { "id", "integer" }, { "what", "string" }, { "value?", "boolean" }, { "others?", "boolean" } });
        b.Handle("custom-layers-panel.rename", [this, &ctx](const Json& p) {
            return Rename(ctx, p.at("id").get<int>(), p.at("name").get<std::string>());
        }, Json{ { "id", "integer" }, { "name", "string" } });
        // Power Rename: [{id, name}, ...], one undo step.
        b.Handle("custom-layers-panel.renameMany", [this, &ctx](const Json& p) {
            return RenameMany(ctx, p.at("items"));
        }, Json{ { "items", "array" } });
        // A click on rows: ids in the panel's order, the clicked row last,
        // whose layer becomes the current one.
        b.Handle("custom-layers-panel.select", [this, &ctx](const Json& p) {
            const auto mode = lp::SelectModeNamed(p.at("mode").get<std::string>());
            if (!mode) throw ipt::MethodError("invalid", "mode is replace, add or toggle.", "mode");
            return Select(ctx, p.at("ids"), *mode);
        }, Json{ { "ids", "array" }, { "mode", "string" } });
        // A drop: the rows top first, and where they go.
        b.Handle("custom-layers-panel.move", [this, &ctx](const Json& p) {
            const auto place = lp::PlaceNamed(p.at("place").get<std::string>());
            if (!place) throw ipt::MethodError("invalid", "place is above, below or into.", "place");
            return Move(ctx, p.at("ids"), p.at("target").get<int>(), *place);
        }, Json{ { "ids", "array" }, { "target", "integer" }, { "place", "string" } });
        // A key the page keeps from Illustrator (see above): copy, cut,
        // paste or selectall.
        b.Handle("custom-layers-panel.command", [this, &ctx](const Json& p) {
            return Command(ctx, p.at("command").get<std::string>());
        }, Json{ { "command", "string" } });
        // The panel is going away: nothing to walk for until one asks again.
        b.Handle("custom-layers-panel.closed", [this](const Json&) {
            Forget();
            return Json{ { "listening", false } };
        });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!layer_ || !art_) {
            ctx.Status().Error("Illustrator did not hand over the layer suites this module needs.");
            return;
        }
        ctx.Status().Ok();
        Forget();
        switches_.Reset();
        ctx.Bridge().Emit("custom-layers-panel.reset", Json{ { "reason", "on" } });
    }

    void Disable(ipt::ModuleContext&) override {
        Forget();
        switches_.Reset();
    }

    // What the walk shows changed: the panel loads the tree again. The
    // selection on or off: sent again.
    void OnSettingsChanged(ipt::ModuleContext& ctx, const ipt::Settings& now, const ipt::Settings& before) override {
        for (const char* key : { "showObjects", "showDecorativeLayers", "pageSize" }) {
            if (now.Values().value(key, Json()) != before.Values().value(key, Json())) {
                Forget();
                ctx.Bridge().Emit("custom-layers-panel.reset", Json{ { "reason", "settings" } });
                return;
            }
        }
        if (now.Values().value("syncSelection", true) != before.Values().value("syncSelection", true) && listening_) {
            Schedule(ctx, "settings", false);
        }
    }

private:
    // --- Ids --------------------------------------------------------------

    void Forget() {
        scheduled_ = false;
        ++generation_; // a walk asked for before this is not wanted
        ids_.clear();
        handles_.clear();
        expanded_.clear();
        sent_ = lp::Snapshot{};
        listening_ = false;
        treeDirty_ = false;
        selectionSent_.reset();
    }

    int IdOf(AIArtHandle art) {
        if (const auto it = ids_.find(art); it != ids_.end()) return it->second;
        const int id = ++next_;
        ids_[art] = id;
        handles_[id] = art;
        return id;
    }

    AIArtHandle HandleOf(int id) const {
        const auto it = handles_.find(id);
        return it == handles_.end() ? nullptr : it->second;
    }

    // --- Reading ------------------------------------------------------------

    lp::Node LayerNode(AILayerHandle layer, AIArtHandle group, int parent, int depth, bool sublayer) {
        lp::Node n;
        n.id = IdOf(group);
        n.parent = parent;
        n.depth = depth;
        n.kind = sublayer ? lp::Kind::Sublayer : lp::Kind::Layer;
        ai::UnicodeString title;
        if (layer_->GetLayerTitle(layer, title) == kNoErr) n.name = title.as_UTF8();
        if (n.name.empty()) n.name = lp::DefaultName(n.kind);
        AIBoolean flag = true;
        if (layer_->GetLayerVisible(layer, &flag) == kNoErr) n.visible = flag;
        flag = true;
        if (layer_->GetLayerEditable(layer, &flag) == kNoErr) n.locked = !flag;
        flag = false;
        if (layer_->GetLayerIsTemplate(layer, &flag) == kNoErr) n.templ = flag;
        flag = true;
        if (layer_->GetLayerPrinted(layer, &flag) == kNoErr) n.printable = flag;
        AIRGBColor color{};
        if (layer_->GetLayerColor(layer, &color) == kNoErr) n.layerColor = lp::Hex(color.red, color.green, color.blue);
        return n;
    }

    bool IsLayerGroup(AIArtHandle art) const {
        ASBoolean is = false;
        return art_->IsArtLayerGroup(art, &is) == kNoErr && is;
    }

    lp::Kind KindOf(AIArtHandle art) const {
        short type = kUnknownArt;
        art_->GetArtType(art, &type);
        switch (type) {
        case kGroupArt: {
            AIBoolean clipped = false;
            if (group_ && group_->GetGroupClipped(art, &clipped) == kNoErr && clipped) return lp::Kind::ClipGroup;
            return lp::Kind::Group;
        }
        case kPathArt: return lp::Kind::Path;
        case kCompoundPathArt: return lp::Kind::Compound;
        case kTextFrameArt: return lp::Kind::Text;
        case kPlacedArt: return lp::Kind::Placed;
        case kRasterArt: return lp::Kind::Raster;
        case kSymbolArt: return lp::Kind::Symbol;
        case kMeshArt: return lp::Kind::Mesh;
        case kPluginArt: return lp::Kind::Plugin;
        default: return lp::Kind::Other;
        }
    }

    lp::Node ArtNode(AIArtHandle art, int parent, int depth, bool showObjects) {
        if (IsLayerGroup(art)) {
            AILayerHandle sub = nullptr;
            if (art_->GetLayerOfArt(art, &sub) == kNoErr && sub) {
                lp::Node n = LayerNode(sub, art, parent, depth, true);
                n.childCount = CountChildren(art, showObjects);
                return n;
            }
        }
        lp::Node n;
        n.id = IdOf(art);
        n.parent = parent;
        n.depth = depth;
        n.kind = KindOf(art);
        ai::UnicodeString name;
        ASBoolean isDefault = false;
        if (art_->GetArtName(art, name, &isDefault) == kNoErr) n.name = name.as_UTF8();
        n.unnamed = isDefault || n.name.empty();
        if (n.name.empty()) n.name = lp::DefaultName(n.kind);
        ai::int32 attr = 0;
        if (art_->GetArtUserAttr(art, kArtHidden | kArtLocked | kArtIsClipMask, &attr) == kNoErr) {
            n.visible = (attr & kArtHidden) == 0;
            n.locked = (attr & kArtLocked) != 0;
            n.clip = (attr & kArtIsClipMask) != 0;
        }
        if (lp::Opens(n.kind)) n.childCount = CountChildren(art, showObjects);
        return n;
    }

    int CountChildren(AIArtHandle parent, bool showObjects) const {
        int count = 0;
        AIArtHandle child = nullptr;
        art_->GetArtFirstChild(parent, &child);
        while (child) {
            if (showObjects || IsLayerGroup(child)) ++count;
            AIArtHandle next = nullptr;
            art_->GetArtSibling(child, &next);
            child = next;
        }
        return count;
    }

    // The top-level layers, and the open rows' children, as far as each is
    // shown; breadth first, so a row opens only under one that is open.
    lp::Snapshot Walk(ipt::ModuleContext& ctx) {
        const double start = NowMs();
        lp::Snapshot s;
        s.children[0];
        s.totals[0] = 0;
        if (!ctx.Docs().HasActive()) return s;
        const bool showObjects = ctx.Settings().Get<bool>("showObjects", true);
        const bool showDecorative = ctx.Settings().Get<bool>("showDecorativeLayers", false);

        std::deque<int> open;
        ai::int32 count = 0;
        layer_->CountLayers(&count);
        for (ai::int32 i = 0; i < count; ++i) {
            AILayerHandle layer = nullptr;
            AIArtHandle group = nullptr;
            if (layer_->GetNthLayer(i, &layer) != kNoErr || !layer || art_->GetFirstArtOfLayer(layer, &group) != kNoErr || !group) {
                continue;
            }
            const bool decorative = ctx.Docs().IsDecorative(layer);
            if (decorative && !showDecorative) continue;
            lp::Node n = LayerNode(layer, group, 0, 0, false);
            n.decorative = decorative;
            n.childCount = CountChildren(group, showObjects);
            s.children[0].push_back(n.id);
            if (expanded_.count(n.id)) open.push_back(n.id);
            s.nodes[n.id] = std::move(n);
        }
        s.totals[0] = static_cast<int>(s.children[0].size());

        while (!open.empty()) {
            const int id = open.front();
            open.pop_front();
            AIArtHandle parent = HandleOf(id);
            if (!parent || !art_->ValidArt(parent, true)) continue;
            const int shown = expanded_[id];
            const int depth = s.nodes[id].depth + 1;
            auto& ids = s.children[id];
            int total = 0;
            AIArtHandle child = nullptr;
            art_->GetArtFirstChild(parent, &child);
            while (child) {
                if (showObjects || IsLayerGroup(child)) {
                    if (total < shown) {
                        lp::Node n = ArtNode(child, id, depth, showObjects);
                        ids.push_back(n.id);
                        if (expanded_.count(n.id) && lp::Opens(n.kind)) open.push_back(n.id);
                        s.nodes[n.id] = std::move(n);
                    }
                    ++total;
                }
                AIArtHandle next = nullptr;
                art_->GetArtSibling(child, &next);
                child = next;
            }
            s.totals[id] = total;
        }
        const double ms = NowMs() - start;
        ++stats_.walks;
        stats_.lastMs = ms;
        stats_.maxMs = std::max(stats_.maxMs, ms);
        stats_.rows = static_cast<int>(s.nodes.size());
        return s;
    }

    // --- Requests -------------------------------------------------------------

    Json DocumentJson(ipt::ModuleContext& ctx) const {
        if (!ctx.Docs().HasActive()) return nullptr;
        return Json{ { "id", ctx.Docs().Active() }, { "name", ctx.Docs().ActiveName() } };
    }

    Json Tree(ipt::ModuleContext& ctx) {
        if (ctx.Docs().Active() != document_) {
            ids_.clear();
            handles_.clear();
            document_ = ctx.Docs().Active();
        }
        expanded_.clear(); // a new tree starts with every row closed in the panel
        sent_ = Walk(ctx);
        listening_ = true;
        treeDirty_ = false;
        Json page = lp::PageJson(sent_, 0, 0);
        page["document"] = DocumentJson(ctx);
        page["version"] = ++version_;
        page["pageSize"] = PageSize(ctx);
        page["selection"] = SelectionNow(ctx, "document");
        return page;
    }

    int PageSize(ipt::ModuleContext& ctx) const { return std::clamp(ctx.Settings().Get<int>("pageSize", 500), 50, 2000); }

    Json Children(ipt::ModuleContext& ctx, int id, int offset) {
        AIArtHandle art = HandleOf(id);
        if (!art || ctx.Docs().Active() != document_ || !art_->ValidArt(art, true)) {
            throw ipt::MethodError("stale", "That row is gone; load the tree again.", "id");
        }
        const int want = std::max(offset, 0) + PageSize(ctx);
        expanded_[id] = std::max(expanded_[id], want);
        sent_ = Walk(ctx);
        treeDirty_ = false;
        Json page = lp::PageJson(sent_, id, offset);
        page["version"] = ++version_;
        page["selection"] = SelectionNow(ctx, "document");
        return page;
    }

    void Collapse(ipt::ModuleContext& ctx, int id) {
        // The row and every open row under it.
        std::set<int> gone{ id };
        bool grew = true;
        while (grew) {
            grew = false;
            for (const auto& [open, shown] : expanded_) {
                const auto node = sent_.nodes.find(open);
                if (!gone.count(open) && node != sent_.nodes.end() && gone.count(node->second.parent)) {
                    gone.insert(open);
                    grew = true;
                }
            }
        }
        for (const int g : gone) expanded_.erase(g);
        sent_ = Walk(ctx);
        treeDirty_ = false;
    }

    // --- Edits ----------------------------------------------------------------

    // A row the panel can change: its art (a layer's group for a layer), and
    // its layer for a layer or sublayer.
    struct Target {
        int id = 0;
        AIArtHandle art = nullptr;
        AILayerHandle layer = nullptr;
        lp::Kind kind = lp::Kind::Other;
        int parent = 0;
    };

    // A row the panel was sent, still in the document; stale when not, and
    // refused for a layer a module keeps for itself.
    Target Resolve(ipt::ModuleContext& ctx, int id) {
        const auto node = sent_.nodes.find(id);
        AIArtHandle art = HandleOf(id);
        if (node == sent_.nodes.end() || !art || ctx.Docs().Active() != document_ || !art_->ValidArt(art, true)) {
            throw ipt::MethodError("stale", "That row is gone; load the tree again.", "id");
        }
        Target t{ id, art, nullptr, node->second.kind, node->second.parent };
        const bool layer = t.kind == lp::Kind::Layer || t.kind == lp::Kind::Sublayer || IsLayerGroup(art);
        if (layer && (art_->GetLayerOfArt(art, &t.layer) != kNoErr || !t.layer)) t.layer = nullptr;
        if (t.layer && ctx.Docs().IsDecorative(t.layer)) {
            throw ipt::MethodError("refused", "A PowerToys module keeps this layer as it is.", "id");
        }
        return t;
    }

    // The rows under the same parent as the panel lists them, shown or not,
    // without the layers modules keep for themselves.
    std::vector<Target> Siblings(ipt::ModuleContext& ctx, const Target& of) {
        std::vector<Target> out;
        if (of.parent == 0) {
            ai::int32 count = 0;
            layer_->CountLayers(&count);
            for (ai::int32 i = 0; i < count; ++i) {
                Target t;
                if (layer_->GetNthLayer(i, &t.layer) != kNoErr || !t.layer || ctx.Docs().IsDecorative(t.layer) ||
                    art_->GetFirstArtOfLayer(t.layer, &t.art) != kNoErr || !t.art) {
                    continue;
                }
                t.kind = lp::Kind::Layer;
                out.push_back(t);
            }
            return out;
        }
        AIArtHandle parent = HandleOf(of.parent);
        if (!parent || !art_->ValidArt(parent, true)) return out;
        const bool showObjects = ctx.Settings().Get<bool>("showObjects", true);
        AIArtHandle child = nullptr;
        art_->GetArtFirstChild(parent, &child);
        while (child) {
            const bool layer = IsLayerGroup(child);
            if (showObjects || layer) {
                Target t;
                t.art = child;
                if (layer && (art_->GetLayerOfArt(child, &t.layer) != kNoErr || !t.layer)) t.layer = nullptr;
                out.push_back(t);
            }
            AIArtHandle next = nullptr;
            art_->GetArtSibling(child, &next);
            child = next;
        }
        return out;
    }

    // Visible, or unlocked.
    bool ReadOn(const Target& t, lp::Column column) const {
        AIBoolean flag = true;
        if (t.layer) {
            if (column == lp::Column::Visible) layer_->GetLayerVisible(t.layer, &flag);
            else layer_->GetLayerEditable(t.layer, &flag);
            return flag;
        }
        ai::int32 attr = 0;
        art_->GetArtUserAttr(t.art, kArtHidden | kArtLocked, &attr);
        return (attr & (column == lp::Column::Visible ? kArtHidden : kArtLocked)) == 0;
    }

    AIErr WriteOn(const Target& t, lp::Column column, bool on) {
        if (t.layer) return column == lp::Column::Visible ? layer_->SetLayerVisible(t.layer, on) : layer_->SetLayerEditable(t.layer, on);
        const ai::int32 which = column == lp::Column::Visible ? kArtHidden : kArtLocked;
        return art_->SetArtUserAttr(t.art, which, on ? 0 : which);
    }

    // Checked now, so the panel hears at once of a row that is gone; done at
    // the next turn of the event loop.
    Json Set(ipt::ModuleContext& ctx, int id, lp::Column column, bool value, bool others) {
        Resolve(ctx, id);
        const int generation = generation_;
        ctx.Tasks().Soon(0, [this, &ctx, id, column, value, others, generation] {
            if (generation != generation_) return; // the tree was loaded again
            Target t;
            try {
                t = Resolve(ctx, id);
            } catch (const ipt::MethodError& e) {
                Edited(ctx, id, "", 0, e.what());
                return;
            }
            std::vector<Target> targets;
            std::vector<bool> want;
            std::string label;
            if (!others) {
                // value is the column's own (locked: true locks); on is
                // visible, or unlocked.
                const bool on = column == lp::Column::Visible ? value : !value;
                targets.push_back(t);
                want.push_back(on);
                label = lp::Label(column, on, false);
            } else {
                targets = Siblings(ctx, t);
                std::vector<bool> on;
                std::size_t clicked = targets.size();
                for (std::size_t i = 0; i < targets.size(); ++i) {
                    on.push_back(ReadOn(targets[i], column));
                    if (targets[i].art == t.art) clicked = i;
                }
                const lp::Others plan = lp::AltClick(on, clicked);
                want = plan.on;
                label = lp::Label(column, !plan.offOthers, true);
            }
            int changed = 0;
            AIErr error = kNoErr;
            std::vector<std::size_t> todo;
            for (std::size_t i = 0; i < targets.size(); ++i) {
                if (ReadOn(targets[i], column) != want[i]) todo.push_back(i);
            }
            if (!todo.empty()) {
                ctx.Edits().Run(label, [&] {
                    for (const std::size_t i : todo) {
                        const AIErr e = WriteOn(targets[i], column, want[i]);
                        if (e == kNoErr) ++changed;
                        else if (error == kNoErr) error = e;
                    }
                });
            }
            Edited(ctx, id, label, changed, error == kNoErr ? "" : "Illustrator refused that change (error " + std::to_string(error) + ").");
        });
        return Json{ { "queued", true } };
    }

    Json Rename(ipt::ModuleContext& ctx, int id, const std::string& name) {
        const Target t = Resolve(ctx, id);
        if (const auto problem = lp::NameProblem(t.kind, name)) throw ipt::MethodError("invalid", *problem, "name");
        const int generation = generation_;
        ctx.Tasks().Soon(0, [this, &ctx, id, name, generation] {
            if (generation != generation_) return;
            Target now;
            try {
                now = Resolve(ctx, id);
            } catch (const ipt::MethodError& e) {
                Edited(ctx, id, "", 0, e.what());
                return;
            }
            const std::string label = lp::RenameLabel();
            AIErr error = kNoErr;
            ctx.Edits().Run(label, [&] {
                const ai::UnicodeString text = ai::UnicodeString::FromUTF8(name);
                error = now.layer ? layer_->SetLayerTitle(now.layer, text) : art_->SetArtName(now.art, text);
            });
            Edited(ctx, id, label, error == kNoErr ? 1 : 0,
                   error == kNoErr ? "" : "Illustrator refused that name (error " + std::to_string(error) + ").");
        });
        return Json{ { "queued", true } };
    }

    // Each row checked now, so the panel hears at once of one that is gone or
    // a name it cannot take; given at the next turn of the event loop, the
    // rows gone by then left out and counted.
    Json RenameMany(ipt::ModuleContext& ctx, const Json& items) {
        std::vector<lp::RenameItem> list;
        if (const auto problem = lp::ReadRenames(items, list)) throw ipt::MethodError("invalid", *problem, "items");
        for (const lp::RenameItem& item : list) {
            const Target t = Resolve(ctx, item.id);
            if (const auto problem = lp::NameProblem(t.kind, item.name)) throw ipt::MethodError("invalid", *problem, "items");
        }
        const int generation = generation_;
        ctx.Tasks().Soon(0, [this, &ctx, list, generation] {
            if (generation != generation_) return;
            std::vector<int> ids;
            std::vector<std::pair<Target, const std::string*>> todo;
            int gone = 0;
            for (const lp::RenameItem& item : list) {
                ids.push_back(item.id);
                try {
                    todo.emplace_back(Resolve(ctx, item.id), &item.name);
                } catch (const ipt::MethodError&) {
                    ++gone;
                }
            }
            const std::string label = lp::PowerRenameLabel();
            int changed = 0;
            AIErr error = kNoErr;
            if (!todo.empty()) {
                ctx.Edits().Run(label, [&] {
                    for (const auto& [t, name] : todo) {
                        const ai::UnicodeString text = ai::UnicodeString::FromUTF8(*name);
                        const AIErr e = t.layer ? layer_->SetLayerTitle(t.layer, text) : art_->SetArtName(t.art, text);
                        if (e == kNoErr) ++changed;
                        else if (error == kNoErr) error = e;
                    }
                });
            }
            std::string problem;
            if (error != kNoErr) {
                problem = "Illustrator refused a name (error " + std::to_string(error) + ").";
            } else if (gone > 0) {
                problem = gone == 1 ? "A row was gone, so it was not renamed."
                                    : std::to_string(gone) + " rows were gone, so they were not renamed.";
            }
            Edited(ctx, 0, label, changed, problem, ids);
        });
        return Json{ { "queued", true }, { "count", list.size() } };
    }

    // After an edit: the walk sends what changed now, rather than after the
    // notices, and the panel hears how it went: of the row id, or of each
    // in ids when the edit was of many.
    void Edited(ipt::ModuleContext& ctx, int id, const std::string& label, int changed, const std::string& problem,
                const std::vector<int>& ids = {}) {
        if (changed > 0) {
            treeDirty_ = true; // its notices come once this returns
            Update(ctx);
        }
        lastEdit_ = Json{ { "id", id }, { "label", label }, { "changed", changed }, { "ok", problem.empty() } };
        if (!ids.empty()) lastEdit_["ids"] = ids;
        if (!problem.empty()) {
            lastEdit_["message"] = problem;
            ctx.Log().Warn(problem);
        }
        ctx.Bridge().Emit("custom-layers-panel.edited", lastEdit_);
    }

    // --- Selection -------------------------------------------------------------

    // Whether anything on a layer is selected (lp::LayerHolds says why it is
    // not the layer's own word): its children's own bits, a sublayer's in
    // turn from its children. Bits only, as the rest of the selection is
    // read: asking Illustrator for its selected art outside a silent edit
    // settled the selection there as an undo step. memo: the layer groups
    // answered in this read.
    bool LayerHolds(AIArtHandle group, std::unordered_map<AIArtHandle, bool>& memo) const {
        if (const auto it = memo.find(group); it != memo.end()) return it->second;
        const bool holds = lp::LayerHolds(
            group,
            [this](AIArtHandle a) {
                AIArtHandle child = nullptr;
                return art_->GetArtFirstChild(a, &child) == kNoErr ? child : nullptr;
            },
            [this](AIArtHandle a) {
                AIArtHandle next = nullptr;
                return art_->GetArtSibling(a, &next) == kNoErr ? next : nullptr;
            },
            [this](AIArtHandle a) { return IsLayerGroup(a); },
            [this](AIArtHandle a) {
                ai::int32 attr = 0;
                art_->GetArtUserAttr(a, kArtSelected, &attr);
                return (attr & kArtSelected) != 0;
            },
            [this, &memo](AIArtHandle sub) { return LayerHolds(sub, memo); });
        memo[group] = holds;
        return holds;
    }

    // Read while the rows the panel holds are as walked (no change since),
    // so their handles are good without asking ValidArt of each.
    lp::Mark MarkOfRow(int id, lp::Kind kind, std::unordered_map<AIArtHandle, bool>& memo) const {
        AIArtHandle art = HandleOf(id);
        if (!art) return lp::Mark::None;
        ai::int32 attr = 0;
        art_->GetArtUserAttr(art, kArtSelected | kArtFullySelected, &attr);
        if (kind == lp::Kind::Layer || kind == lp::Kind::Sublayer) {
            return lp::LayerMark(LayerHolds(art, memo), (attr & kArtFullySelected) != 0);
        }
        return lp::MarkOf(kind, (attr & kArtSelected) != 0, (attr & kArtFullySelected) != 0);
    }

    lp::Selection ReadSelection(ipt::ModuleContext& ctx) {
        const double start = NowMs();
        lp::Selection s;
        if (!ctx.Settings().Get<bool>("syncSelection", true) || !ctx.Docs().HasActive()) return s;
        std::unordered_map<AIArtHandle, bool> memo;
        for (const auto& [id, node] : sent_.nodes) {
            const lp::Mark mark = MarkOfRow(id, node.kind, memo);
            if (mark == lp::Mark::Full) s.selected.push_back(id);
            else if (mark == lp::Mark::Partial) s.partial.push_back(id);
        }
        std::sort(s.selected.begin(), s.selected.end());
        std::sort(s.partial.begin(), s.partial.end());
        AILayerHandle current = nullptr;
        AIArtHandle group = nullptr;
        if (layer_->GetCurrentLayer(&current) == kNoErr && current && art_->GetFirstArtOfLayer(current, &group) == kNoErr && group) {
            const auto it = ids_.find(group);
            if (it != ids_.end() && sent_.nodes.count(it->second)) s.current = it->second;
        }
        stats_.lastSelectionReadMs = NowMs() - start;
        return s;
    }

    // As the tree and its pages carry it; what the panel holds after.
    Json SelectionNow(ipt::ModuleContext& ctx, const std::string& cause) {
        selectionSent_ = ReadSelection(ctx);
        return lp::SelectionJson(*selectionSent_, ++selectionVersion_, cause);
    }

    // After a change, or the panel's click: sent when it differs, and always
    // after a click, which waits for its answer.
    void SendSelection(ipt::ModuleContext& ctx, double changed) {
        lp::Selection now = ReadSelection(ctx);
        const bool asked = askedAt_ > 0;
        if (!asked && selectionSent_ && *selectionSent_ == now) return;
        selectionSent_ = std::move(now);
        Json j = lp::SelectionJson(*selectionSent_, ++selectionVersion_, asked ? "panel" : "document");
        if (asked) {
            j["refused"] = refused_;
            stats_.lastSelectMs = NowMs() - askedAt_;
            askedAt_ = 0;
            refused_ = 0;
        } else {
            stats_.lastSelectionMs = changed ? NowMs() - changed : 0;
        }
        ++stats_.selections;
        ctx.Bridge().Emit("custom-layers-panel.selection", std::move(j));
    }

    // Hidden or locked, or in a hidden or locked group or layer: such art
    // cannot be selected, in the native panel or here.
    bool Selectable(AIArtHandle art) const {
        for (AIArtHandle a = art; a && !IsLayerGroup(a);) {
            ai::int32 attr = 0;
            art_->GetArtUserAttr(a, kArtHidden | kArtLocked, &attr);
            if (attr) return false;
            AIArtHandle up = nullptr;
            if (art_->GetArtParent(a, &up) != kNoErr) break;
            a = up;
        }
        AILayerHandle layer = nullptr;
        if (art_->GetLayerOfArt(art, &layer) != kNoErr) layer = nullptr;
        while (layer) {
            AIBoolean visible = true, editable = true;
            layer_->GetLayerVisible(layer, &visible);
            layer_->GetLayerEditable(layer, &editable);
            if (!visible || !editable) return false;
            AILayerHandle parent = nullptr;
            if (layer_->GetLayerParent(layer, &parent) != kNoErr) break;
            layer = parent;
        }
        return true;
    }

    // A layer's row selects what on it can be selected, as the native
    // panel's selection column does.
    void SetSelected(int id, lp::Kind kind, bool on) {
        AIArtHandle art = HandleOf(id);
        if (!art) return;
        AILayerHandle layer = nullptr;
        if ((kind == lp::Kind::Layer || kind == lp::Kind::Sublayer) && art_->GetLayerOfArt(art, &layer) == kNoErr && layer) {
            if (on) layer_->SelectArtOnLayer(layer);
            else layer_->DeselectArtOnLayer(layer);
            return;
        }
        SetSelectedDeep(art, on);
    }

    // A group's own bit does not hold: Illustrator sets a container's
    // selection from what is in it once the plug-in returns. So everything
    // in it is selected, and the group with it.
    void SetSelectedDeep(AIArtHandle art, bool on) {
        art_->SetArtUserAttr(art, kArtSelected, on ? kArtSelected : 0);
        short type = kUnknownArt;
        art_->GetArtType(art, &type);
        if (type != kGroupArt && type != kCompoundPathArt) return;
        AIArtHandle child = nullptr;
        art_->GetArtFirstChild(art, &child);
        while (child) {
            SetSelectedDeep(child, on);
            AIArtHandle next = nullptr;
            art_->GetArtSibling(child, &next);
            child = next;
        }
    }

    Json Select(ipt::ModuleContext& ctx, const Json& ids, lp::SelectMode mode) {
        if (!ctx.Settings().Get<bool>("syncSelection", true)) {
            throw ipt::MethodError("refused", "Following the selection is off in this panel's settings.", "ids");
        }
        if (ids.size() > lp::kMaxSelect) throw ipt::MethodError("invalid", "That is too many rows at once.", "ids");
        std::vector<int> list;
        list.reserve(ids.size());
        for (const Json& v : ids) {
            if (!v.is_number_integer()) throw ipt::MethodError("invalid", "ids are row ids.", "ids");
            const int id = v.get<int>();
            if (!sent_.nodes.count(id) || ctx.Docs().Active() != document_) {
                throw ipt::MethodError("stale", "That row is gone; load the tree again.", "ids");
            }
            list.push_back(id);
        }
        const int generation = generation_;
        const double asked = NowMs();
        ctx.Tasks().Soon(0, [this, &ctx, list, mode, generation, asked] {
            if (generation != generation_) return;
            if (treeDirty_) Update(ctx); // the rows as the document has them now
            if (generation != generation_) return;
            std::vector<std::pair<int, lp::Mark>> rows;
            std::unordered_map<AIArtHandle, bool> memo;
            for (const int id : list) {
                const auto node = sent_.nodes.find(id);
                if (node != sent_.nodes.end()) rows.push_back({ id, MarkOfRow(id, node->second.kind, memo) });
            }
            const lp::SelectPlan plan = lp::PlanSelect(mode, rows);
            std::vector<int> select;
            for (const int id : plan.select) {
                if (Selectable(HandleOf(id))) select.push_back(id);
            }
            const int refused = static_cast<int>(plan.select.size() - select.size());
            // Nothing of it can be selected: the selection stays as it was,
            // as in the native panel.
            if (select.empty() && plan.deselect.empty()) {
                askedAt_ = asked;
                refused_ = refused;
                Schedule(ctx, "select", false);
                return;
            }
            ctx.Edits().Run("PowerToys: Select", [&] {
                if (plan.clearFirst && match_) match_->DeselectAll();
                for (const int id : plan.deselect) SetSelected(id, sent_.nodes.at(id).kind, false);
                for (const int id : select) SetSelected(id, sent_.nodes.at(id).kind, true);
                // The clicked row's layer is the current one, as in the
                // native panel, locked or not.
                if (!list.empty() && sent_.nodes.count(list.back())) {
                    AILayerHandle layer = nullptr;
                    if (art_->GetLayerOfArt(HandleOf(list.back()), &layer) == kNoErr && layer) layer_->SetCurrentLayer(layer);
                }
            }, ipt::UndoMode::Silent);
            askedAt_ = asked;
            refused_ = refused;
            // Read at the next turn: Illustrator settles the groups' and
            // layers' selection once this returns.
            Schedule(ctx, "select", false);
        });
        return Json{ { "queued", true } };
    }

    // --- Keys the page keeps ---------------------------------------------------------

    // Copy, Cut, Paste or Select All, as the menu item runs it. At the next
    // turn of the event loop, as the panel's selection is (Select), so a
    // row clicked and copied at once copies that row; Illustrator settles a
    // selection once the context that made it ends, which is before this.
    Json Command(ipt::ModuleContext& ctx, const std::string& name) {
        if (!lp::IsPanelCommand(name)) throw ipt::MethodError("invalid", "command is copy, cut, paste or selectall.", "command");
        if (!menu_ || !command_) throw ipt::MethodError("unavailable", "Illustrator did not hand over its menu suites.", "command");
        if (!ctx.Docs().HasActive()) throw ipt::MethodError("refused", "No document is open.", "command");
        ctx.Tasks().Soon(0, [this, &ctx, name] {
            AICommandID id = 0;
            AIErr error = command_->GetCommandIDFromName(name.c_str(), &id);
            if (error == kNoErr && id) error = menu_->InvokeMenuAction(id);
            else if (error == kNoErr) error = kBadParameterErr;
            ++stats_.commands;
            lastCommand_ = Json{ { "command", name }, { "ok", error == kNoErr } };
            if (error != kNoErr) {
                lastCommand_["error"] = error;
                Edited(ctx, 0, "", 0, "Illustrator did not run " + name + " (error " + std::to_string(error) + ").");
            }
        });
        return Json{ { "queued", true } };
    }

    // --- Moving -------------------------------------------------------------------

    // The clipping path of a clipping group, which rows dropped into it go
    // under, shown or not; 0 when it has none.
    int ClipPathOf(int group) {
        AIArtHandle art = HandleOf(group);
        if (!art) return 0;
        AIArtHandle child = nullptr;
        art_->GetArtFirstChild(art, &child);
        while (child) {
            ai::int32 attr = 0;
            art_->GetArtUserAttr(child, kArtIsClipMask, &attr);
            if (attr & kArtIsClipMask) return IdOf(child);
            AIArtHandle next = nullptr;
            art_->GetArtSibling(child, &next);
            child = next;
        }
        return 0;
    }

    Json Move(ipt::ModuleContext& ctx, const Json& ids, int target, lp::Place place) {
        if (ids.size() > lp::kMaxSelect) throw ipt::MethodError("invalid", "That is too many rows at once.", "ids");
        std::vector<int> list;
        for (const Json& v : ids) {
            if (!v.is_number_integer()) throw ipt::MethodError("invalid", "ids are row ids.", "ids");
            list.push_back(v.get<int>());
        }
        if (ctx.Docs().Active() != document_) throw ipt::MethodError("stale", "That row is gone; load the tree again.", "ids");
        // Checked now, so the panel can say why at once, and again when made.
        if (const auto problem = lp::MoveProblem(list, target, place, sent_.nodes)) {
            throw ipt::MethodError(problem->rfind("That row is gone", 0) == 0 ? "stale" : "refused", *problem, "ids");
        }
        const int generation = generation_;
        ctx.Tasks().Soon(0, [this, &ctx, list, target, place, generation] {
            if (generation != generation_) return;
            if (treeDirty_) Update(ctx); // the rows as the document has them now
            if (generation != generation_) return;
            if (const auto problem = lp::MoveProblem(list, target, place, sent_.nodes)) {
                Edited(ctx, target, "", 0, *problem);
                return;
            }
            const std::vector<int> rows = lp::TopMost(list, sent_.nodes);
            const int clip = place == lp::Place::Into && sent_.nodes.at(target).kind == lp::Kind::ClipGroup ? ClipPathOf(target) : 0;
            const std::vector<lp::Step> steps = lp::PlanMove(rows, target, place, clip);
            std::vector<AIArtHandle> moved;
            for (const int id : rows) moved.push_back(HandleOf(id));
            const std::string label = "PowerToys: Move";
            AIErr error = kNoErr;
            int changed = 0;
            ctx.Edits().Run(label, [&] {
                for (const lp::Step& step : steps) {
                    const AIPaintOrder order = step.order == lp::Order::Above   ? kPlaceAbove
                                             : step.order == lp::Order::Below ? kPlaceBelow
                                                                              : kPlaceInsideOnTop;
                    const AIErr e = art_->ReorderArt(HandleOf(step.id), static_cast<ai::int16>(order), HandleOf(step.prep));
                    if (e == kNoErr) ++changed;
                    else if (error == kNoErr) error = e;
                }
            });
            // Never lose art: every row moved is still in the document.
            for (AIArtHandle art : moved) {
                if (!art || !art_->ValidArt(art, true)) {
                    ctx.Log().Error("a row moved by the panel is no longer in the document");
                    break;
                }
            }
            Edited(ctx, target, label, changed,
                   error == kNoErr ? "" : "Illustrator refused that move (error " + std::to_string(error) + ").");
        });
        return Json{ { "queued", true } };
    }

    // --- Live updates -----------------------------------------------------------

    // Changes are coalesced for 50 ms from the first one, not from the last:
    // Illustrator can send notices for a while after one edit, and a walk
    // put off by each would show the edit late. Timed by the event loop
    // (Soon): Illustrator's idle timer went seconds without a tick while it
    // was in the background, and so did timers of our own (Windows slows a
    // background program's timers). So a change is walked at the next turn
    // of the loop, once the notices in hand are in; one edit's notices can
    // come in two waves, each walked. Only a storm (a fourth walk within
    // 50 ms of the last) is coalesced by the timer.
    // treeChanged false: only the selection is read again.
    void Schedule(ipt::ModuleContext& ctx, const char* name, bool treeChanged = true) {
        notices_.push_front({ name, NowMs() });
        while (notices_.size() > 12) notices_.pop_back();
        if (treeChanged) treeDirty_ = true;
        if (scheduled_) return;
        scheduled_ = true;
        changeAt_ = NowMs();
        const int generation = generation_;
        const double asked = NowMs();
        const bool storm = burst_ >= 3 && asked - lastWalkAt_ < kCoalesceMs;
        const int delay = storm ? kCoalesceMs : 0;
        ctx.Tasks().Soon(delay, [this, &ctx, generation, asked] {
            stats_.lastWaitMs = NowMs() - asked;
            stats_.maxWaitMs = std::max(stats_.maxWaitMs, stats_.lastWaitMs);
            if (generation == generation_) Update(ctx);
        });
    }

    void Update(ipt::ModuleContext& ctx) {
        scheduled_ = false;
        const double changed = changeAt_;
        changeAt_ = 0;
        if (!listening_) return;
        if (ctx.Docs().Active() != document_) {
            // Another document, or none: the panel loads the tree again.
            Forget();
            ++stats_.resets;
            ctx.Bridge().Emit("custom-layers-panel.reset", Json{ { "reason", "document" } });
            return;
        }
        if (treeDirty_ && !WalkAndSend(ctx, changed)) return;
        SendSelection(ctx, changed);
    }

    // False when the panel is to load the tree again.
    bool WalkAndSend(ipt::ModuleContext& ctx, double changed) {
        treeDirty_ = false;
        const double walkAt = NowMs();
        burst_ = walkAt - lastWalkAt_ < kCoalesceMs ? burst_ + 1 : 0;
        lastWalkAt_ = walkAt;
        lp::Snapshot now = Walk(ctx);
        const lp::Delta d = lp::Diff(sent_, now);
        if (d.Empty()) return true;
        if (d.reset) {
            Forget();
            ++stats_.resets;
            ctx.Bridge().Emit("custom-layers-panel.reset", Json{ { "reason", "large" } });
            return false;
        }
        Json delta = lp::DeltaJson(d, now, ++version_);
        sent_ = std::move(now);
        ++stats_.deltas;
        stats_.lastDeltaMs = changed ? NowMs() - changed : 0;
        ctx.Bridge().Emit("custom-layers-panel.delta", std::move(delta));
        return true;
    }

    Json StateJson(ipt::ModuleContext& ctx) {
        Json open = Json::array();
        for (const auto& [id, shown] : expanded_) open.push_back({ { "id", id }, { "shown", shown } });
        Json notices = Json::array();
        const double now = NowMs();
        for (const auto& [name, at] : notices_) notices.push_back({ { "name", name }, { "agoMs", static_cast<int>(now - at) } });
        // For scenarios: the undo steps a person can take, and the last edit.
        Json undo = nullptr;
        ai::int32 past = 0, future = 0;
        if (undo_ && ctx.Docs().HasActive() && undo_->CountTransactions(&past, &future) == kNoErr) {
            undo = Json{ { "past", past }, { "future", future } };
        }
        return Json{ { "document", DocumentJson(ctx) },
                     { "listening", listening_ },
                     { "undo", undo },
                     { "lastEdit", lastEdit_ },
                     { "lastCommand", lastCommand_ },
                     { "switches", switches_.StateJson() },
                     { "version", version_ },
                     { "expanded", open },
                     { "rows", sent_.nodes.size() },
                     { "notices", notices },
                     { "stats", { { "walks", stats_.walks }, { "lastWalkMs", stats_.lastMs }, { "maxWalkMs", stats_.maxMs },
                                  { "deltas", stats_.deltas }, { "resets", stats_.resets }, { "commands", stats_.commands },
                                  { "lastDeltaMs", stats_.lastDeltaMs }, { "lastWaitMs", stats_.lastWaitMs },
                                  { "maxWaitMs", stats_.maxWaitMs }, { "selections", stats_.selections },
                                  { "lastSelectionMs", stats_.lastSelectionMs }, { "lastSelectMs", stats_.lastSelectMs },
                                  { "lastSelectionReadMs", stats_.lastSelectionReadMs } } } };
    }

    AILayerSuite* layer_ = nullptr;
    AIArtSuite* art_ = nullptr;
    AIGroupSuite* group_ = nullptr;
    AIUndoSuite* undo_ = nullptr;
    AIMatchingArtSuite* match_ = nullptr;
    AIMenuSuite* menu_ = nullptr;
    AICommandManagerSuite* command_ = nullptr;

    std::unordered_map<AIArtHandle, int> ids_;
    std::unordered_map<int, AIArtHandle> handles_;
    int next_ = 0;
    std::map<int, int> expanded_; // open rows: how many children are shown
    lp::Snapshot sent_;           // what the panel holds
    ipt::DocId document_ = ipt::kNoDocument;
    bool listening_ = false;      // the panel has asked for the tree
    int version_ = 0;
    double changeAt_ = 0;
    bool scheduled_ = false;
    int generation_ = 0;
    double lastWalkAt_ = 0;
    int burst_ = 0; // walks in a row, each within 50 ms of the one before
    std::deque<std::pair<const char*, double>> notices_; // the last ones, for troubleshooting
    Json lastEdit_ = nullptr;
    Json lastCommand_ = nullptr; // the last key the page kept, for scenarios
    lp::Switches switches_;
    bool treeDirty_ = false;                   // a change to walk for, not only the selection
    std::optional<lp::Selection> selectionSent_; // what the panel holds
    int selectionVersion_ = 0;
    double askedAt_ = 0; // a click's selection, waiting to be read
    int refused_ = 0;    // rows of it hidden or locked
    struct {
        int walks = 0, deltas = 0, resets = 0, rows = 0, selections = 0, commands = 0;
        double lastMs = 0, maxMs = 0, lastDeltaMs = 0, lastWaitMs = 0, maxWaitMs = 0;
        double lastSelectionMs = 0, lastSelectMs = 0, lastSelectionReadMs = 0;
    } stats_;
};

} // namespace

IPT_REGISTER_MODULE(CustomLayersPanelModule, "custom-layers-panel")
