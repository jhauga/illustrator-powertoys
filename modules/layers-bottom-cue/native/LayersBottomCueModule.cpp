// Layers Bottom Cue: an end marker layer kept under the last layer, or a
// highlight color on the bottom layer, so the bottom of the Layers panel is
// obvious. The rules are in logic/Planner; this side reads the layers,
// carries out plans, and handles saves.
//
// From spike S6 and its checks: edits are deferred out of notifiers and run in an
// undo context of their own; the marker moves by ReorderArt of its layer
// group, never by delete and re-insert; changes during the person's undo
// and redo are left alone; edits in the write notifiers run at once.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Planner.h"

#include "AIArt.h"
#include "AIDocument.h"
#include "AIIsolationMode.h"
#include "AILayer.h"
#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace {

namespace bc = ipt::bottom_cue;

constexpr const char* kId = "layers-bottom-cue";
constexpr const char* kLabel = "PowerToys: Bottom Cue";
constexpr int kDebounceMs = 100;

// Why a check was asked for: it decides how its edit joins the undo history.
enum class Cause {
    Housekeeping = 0, // opened, new, brought forward: never an undo step
    Settings = 1,     // a setting changed: an undo step of its own
    Person = 2,       // the person changed layers: joined to their step
};

struct WriteState {
    bool stripped = false;
};

template <typename T>
T* Acquire(ipt::ModuleContext& ctx, const char* name, int version) {
    return static_cast<T*>(const_cast<void*>(ctx.Host().Suite(name, version)));
}

std::string Hex(const bc::Rgb& c) {
    char text[8];
    std::snprintf(text, sizeof(text), "#%02X%02X%02X", c.r >> 8, c.g >> 8, c.b >> 8);
    return text;
}

class LayersBottomCueModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        layer_ = Acquire<AILayerSuite>(ctx, kAILayerSuite, kAILayerSuiteVersion);
        art_ = Acquire<AIArtSuite>(ctx, kAIArtSuite, kAIArtSuiteVersion);
        document_ = Acquire<AIDocumentSuite>(ctx, kAIDocumentSuite, kAIDocumentSuiteVersion);
        isolation_ = Acquire<AIIsolationModeSuite>(ctx, kAIIsolationModeSuite, kAIIsolationModeSuiteVersion);

        for (const char* name : { ipt::notifiers::DocumentOpened, ipt::notifiers::DocumentNew, ipt::notifiers::DocumentChanged }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx](const ipt::Notice&) { Schedule(ctx, Cause::Housekeeping); });
        }
        for (const char* name : { ipt::notifiers::LayerSet, ipt::notifiers::LayerDeletion, ipt::notifiers::LayerOptions,
                                  ipt::notifiers::LayerListChanged, ipt::notifiers::ArtPropertiesChanged }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx](const ipt::Notice& n) {
                if (n.selfInflicted || n.duringUndo) return; // our own echo, or the person's Ctrl+Z
                Schedule(ctx, Cause::Person);
            });
        }
        ctx.Notifiers().Subscribe(ipt::notifiers::DocumentWritePreprocess, [this, &ctx](const ipt::Notice& n) { BeforeWrite(ctx, n); });
        ctx.Notifiers().Subscribe(ipt::notifiers::DocumentWritePostprocess, [this, &ctx](const ipt::Notice& n) { AfterWrite(ctx, n); });

        ctx.Bridge().Handle("layers-bottom-cue.state", [this, &ctx](const nlohmann::json&) { return StateJson(ctx); });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!layer_ || !art_ || !document_) {
            ctx.Status().Error("Illustrator did not hand over the layer suites this module needs.");
            return;
        }
        ctx.Status().Ok();
        Schedule(ctx, Cause::Housekeeping);
    }

    // The front document is cleaned now; the core cleans each other open
    // document when it next comes forward (it removes decorative layers and
    // puts colors back for modules that are off).
    void Disable(ipt::ModuleContext& ctx) override {
        pending_ = -1;
        if (!layer_ || !ctx.Docs().HasActive()) return;
        std::vector<AILayerHandle> handles;
        if (bc::PlanClear(Read(ctx, handles)).empty()) return;
        ctx.Edits().Run(std::string(kLabel) + " Off", [this, &ctx] {
            std::vector<AILayerHandle> now;
            const auto layers = Read(ctx, now);
            Apply(ctx, now, bc::PlanClear(layers));
        }, ipt::UndoMode::Normal);
    }

    void OnSettingsChanged(ipt::ModuleContext& ctx, const ipt::Settings&, const ipt::Settings&) override {
        Schedule(ctx, Cause::Settings);
    }

private:
    bc::Options OptionsFor(ipt::ModuleContext& ctx) const {
        const auto& s = ctx.Settings();
        bc::Options o;
        o.mode = s.Get<std::string>("mode", "endMarker") == "bottomHighlight" ? bc::Mode::BottomHighlight : bc::Mode::EndMarker;
        o.markerName = s.Get<std::string>("markerName", "end");
        if (const auto c = bc::ParseHex(s.Get<std::string>("highlightColor", "#FF00FF"))) o.highlight = *c;
        return o;
    }

    bool Modified() const {
        AIBoolean modified = false;
        return document_ && document_->GetDocumentModified(&modified) == kNoErr && modified;
    }

    // --- Reading --------------------------------------------------------

    std::vector<bc::Layer> Read(ipt::ModuleContext& ctx, std::vector<AILayerHandle>& handles) const {
        std::vector<bc::Layer> out;
        handles.clear();
        ai::int32 count = 0;
        if (!layer_ || layer_->CountLayers(&count) != kNoErr) return out;
        AILayerHandle current = nullptr;
        layer_->GetCurrentLayer(&current);
        for (ai::int32 i = 0; i < count; ++i) {
            AILayerHandle h = nullptr;
            if (layer_->GetNthLayer(i, &h) != kNoErr || !h) continue;
            bc::Layer l;
            ai::UnicodeString title;
            layer_->GetLayerTitle(h, title);
            l.title = title.as_UTF8();
            AIBoolean flag = false;
            layer_->GetLayerVisible(h, &flag);
            l.visible = flag;
            layer_->GetLayerEditable(h, &flag);
            l.editable = flag;
            layer_->GetLayerPrinted(h, &flag);
            l.printable = flag;
            AIBoolean art = false;
            layer_->LayerHasArt(h, &art);
            l.hasArt = art;
            AIRGBColor color;
            layer_->GetLayerColor(h, &color);
            l.color = bc::Rgb{ color.red, color.green, color.blue };
            l.current = h == current;
            std::string owner;
            l.marker = ctx.Docs().IsDecorative(h, &owner) && owner == kId;
            owner.clear();
            l.recolored = ctx.Docs().IsLayerRecolored(h, &owner) && owner == kId;
            out.push_back(std::move(l));
            handles.push_back(h);
        }
        return out;
    }

    // --- Checking and repairing -----------------------------------------

    void Schedule(ipt::ModuleContext& ctx, Cause cause) {
        ++stats_.scheduled;
        pending_ = std::max(pending_, static_cast<int>(cause));
        ctx.Tasks().Debounce("check", kDebounceMs, [this, &ctx] { Check(ctx); });
    }

    void Check(ipt::ModuleContext& ctx) {
        const int cause = pending_;
        pending_ = -1;
        ++stats_.checked;
        if (cause < 0 || !layer_ || !ctx.Docs().HasActive()) return;
        if (isolation_ && isolation_->IsInIsolationMode()) return; // the isolated tree is all the panel shows
        std::vector<AILayerHandle> handles;
        // The check itself, timed for its budget (under 20 ms with 1,000 layers).
        const auto start = std::chrono::steady_clock::now();
        const auto layers = Read(ctx, handles);
        const bool none = bc::Plan(layers, OptionsFor(ctx)).empty();
        stats_.lastCheckMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        stats_.maxCheckMs = std::max(stats_.maxCheckMs, stats_.lastCheckMs);
        stats_.lastLayers = static_cast<int>(layers.size());
        if (none) return;
        ++stats_.planned;

        const ipt::UndoMode mode = cause == static_cast<int>(Cause::Person)     ? ipt::UndoMode::MergeWithUser
                                   : cause == static_cast<int>(Cause::Settings) ? ipt::UndoMode::Normal
                                                                                : ipt::UndoMode::Silent;
        // Housekeeping is Silent, and a Silent deferred edit leaves a clean
        // document clean.
        ctx.Edits().Defer(kLabel, [this, &ctx] {
            // Read again: the document may have changed while this waited.
            std::vector<AILayerHandle> now;
            const auto layers = Read(ctx, now);
            ++stats_.applied;
            Apply(ctx, now, bc::Plan(layers, OptionsFor(ctx)));
        }, mode);
    }

    void MakeMarker(ipt::ModuleContext& ctx, AILayerHandle m) {
        const bc::Options o = OptionsFor(ctx);
        layer_->SetLayerEditable(m, true);
        layer_->SetLayerTitle(m, ai::UnicodeString::FromUTF8(o.markerName));
        AIRGBColor gray;
        gray.red = bc::kMarkerColor.r;
        gray.green = bc::kMarkerColor.g;
        gray.blue = bc::kMarkerColor.b;
        layer_->SetLayerColor(m, gray);
        layer_->SetLayerVisible(m, false);
        layer_->SetLayerPrinted(m, false);
        layer_->SetLayerEditable(m, false);
    }

    bool MoveLast(AILayerHandle m) {
        ai::int32 count = 0;
        layer_->CountLayers(&count);
        AILayerHandle last = nullptr;
        if (count < 2 || layer_->GetNthLayer(count - 1, &last) != kNoErr || !last || last == m) return true;
        AIArtHandle markerGroup = nullptr;
        AIArtHandle lastGroup = nullptr;
        if (art_->GetFirstArtOfLayer(m, &markerGroup) || art_->GetFirstArtOfLayer(last, &lastGroup)) return false;
        if (art_->ReorderArt(markerGroup, kPlaceBelow, lastGroup) == kNoErr) return true;
        layer_->SetLayerEditable(m, true); // a locked layer can refuse to move
        const bool moved = art_->ReorderArt(markerGroup, kPlaceBelow, lastGroup) == kNoErr;
        layer_->SetLayerEditable(m, false);
        return moved;
    }

    void Apply(ipt::ModuleContext& ctx, const std::vector<AILayerHandle>& handles, const std::vector<bc::Action>& plan) {
        const auto at = [&](int i) -> AILayerHandle { return i >= 0 && i < static_cast<int>(handles.size()) ? handles[static_cast<size_t>(i)] : nullptr; };
        AILayerHandle created = nullptr;
        for (const bc::Action& a : plan) {
            AILayerHandle h = a.layer >= 0 ? at(a.layer) : nullptr;
            switch (a.step) {
            case bc::Step::Adopt:
                ctx.Docs().ClearDecorative(h);
                layer_->SetLayerEditable(h, true);
                layer_->SetLayerVisible(h, true);
                layer_->SetLayerPrinted(h, true);
                ctx.Log().Info("the end marker held art, so it is an ordinary layer now");
                break;
            case bc::Step::RestoreColor: ctx.Docs().RestoreLayerColor(h); break;
            case bc::Step::DeleteMarker:
                layer_->SetLayerEditable(h, true);
                layer_->DeleteLayer(h);
                break;
            case bc::Step::CreateLayer:
                if (layer_->InsertLayer(nullptr, kPlaceAboveAll, &created) == kNoErr && created) {
                    layer_->SetLayerTitle(created, ai::UnicodeString::FromUTF8("Layer 1"));
                    layer_->SetCurrentLayer(created);
                }
                break;
            case bc::Step::CreateMarker: {
                AILayerHandle m = nullptr;
                if (layer_->InsertLayer(nullptr, kPlaceBelowAll, &m) == kNoErr && m) {
                    MakeMarker(ctx, m);
                    ctx.Docs().MarkDecorative(m);
                }
                break;
            }
            case bc::Step::MoveMarkerLast:
                if (!MoveLast(h)) ctx.Log().Warn("the end marker could not be moved to the bottom");
                break;
            case bc::Step::FixMarker: MakeMarker(ctx, h); break;
            case bc::Step::MakeCurrent: layer_->SetCurrentLayer(h); break;
            case bc::Step::Highlight: {
                const bc::Rgb c = OptionsFor(ctx).highlight;
                ctx.Docs().RecolorLayer(h, c.r, c.g, c.b);
                break;
            }
            }
        }
        KeepMarkerNotCurrent(ctx);
    }

    // New layers can arrive current: a marker never stays so.
    void KeepMarkerNotCurrent(ipt::ModuleContext& ctx) {
        AILayerHandle current = nullptr;
        if (layer_->GetCurrentLayer(&current) != kNoErr || !current) return;
        std::string owner;
        if (!ctx.Docs().IsDecorative(current, &owner) || owner != kId) return;
        AILayerHandle above = nullptr;
        if (layer_->GetPrevLayer(current, &above) == kNoErr && above) layer_->SetCurrentLayer(above);
    }

    // --- Saves ----------------------------------------------------------

    // Best effort (S6): what is taken out here stays out of Save As, Save a
    // Copy, script saves and snapshots, but a Save in the background writes
    // the document as it was before this ran.
    void BeforeWrite(ipt::ModuleContext& ctx, const ipt::Notice& n) {
        if (!layer_ || n.document == ipt::kNoDocument) return;
        const bc::Options o = OptionsFor(ctx);
        const bool strip = o.mode == bc::Mode::EndMarker ? ctx.Settings().Get<bool>("stripMarkerOnSave", true)
                                                         : ctx.Settings().Get<bool>("restoreColorOnSave", true);
        if (!strip) return;
        std::vector<AILayerHandle> handles;
        const auto layers = Read(ctx, handles);
        std::vector<bc::Action> clear = bc::PlanClear(layers);
        if (clear.empty()) return;
        WriteState& st = ctx.Docs().State<WriteState>(n.document);
        st.stripped = ctx.Edits().RunDuringWrite([this, &ctx, handles, clear] { Apply(ctx, handles, clear); });
    }

    void AfterWrite(ipt::ModuleContext& ctx, const ipt::Notice& n) {
        if (!layer_ || n.document == ipt::kNoDocument) return;
        WriteState& st = ctx.Docs().State<WriteState>(n.document);
        if (!st.stripped) return;
        st.stripped = false;
        ctx.Edits().RunDuringWrite([this, &ctx] {
            std::vector<AILayerHandle> now;
            const auto layers = Read(ctx, now);
            Apply(ctx, now, bc::Plan(layers, OptionsFor(ctx)));
        });
    }

    // --- For tests and troubleshooting ----------------------------------

    nlohmann::json StateJson(ipt::ModuleContext& ctx) {
        nlohmann::json out{ { "mode", ctx.Settings().Get<std::string>("mode", "endMarker") } };
        if (!ctx.Docs().HasActive()) return out;
        std::vector<AILayerHandle> handles;
        const auto layers = Read(ctx, handles);
        nlohmann::json list = nlohmann::json::array();
        for (const auto& l : layers) {
            list.push_back({ { "title", l.title }, { "marker", l.marker }, { "visible", l.visible }, { "editable", l.editable },
                             { "printable", l.printable }, { "current", l.current }, { "recolored", l.recolored },
                             { "hasArt", l.hasArt }, { "color", Hex(l.color) } });
        }
        nlohmann::json plan = nlohmann::json::array();
        for (const auto& a : bc::Plan(layers, OptionsFor(ctx))) plan.push_back({ { "step", bc::StepName(a.step) }, { "layer", a.layer } });
        out["layers"] = list;
        out["plan"] = plan;
        out["stats"] = { { "scheduled", stats_.scheduled }, { "checked", stats_.checked }, { "planned", stats_.planned },
                         { "applied", stats_.applied }, { "lastCheckMs", stats_.lastCheckMs }, { "maxCheckMs", stats_.maxCheckMs },
                         { "lastLayers", stats_.lastLayers } };
        out["modified"] = Modified();
        return out;
    }

    AILayerSuite* layer_ = nullptr;
    AIArtSuite* art_ = nullptr;
    AIDocumentSuite* document_ = nullptr;
    AIIsolationModeSuite* isolation_ = nullptr;
    int pending_ = -1;
    struct {
        int scheduled = 0, checked = 0, planned = 0, applied = 0, lastLayers = 0;
        double lastCheckMs = 0, maxCheckMs = 0;
    } stats_;
};

} // namespace

IPT_REGISTER_MODULE(LayersBottomCueModule, "layers-bottom-cue")
