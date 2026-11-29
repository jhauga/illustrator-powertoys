// The spike probes: experiments that answer open design questions (spikes S1
// to S6) before modules rely on the answers. Built only with IPT_SPIKES=ON.
// Each probe writes JSON lines to <logs>/spikes/<spike>-<day>.jsonl; the
// drivers in ../drivers run the scripted parts, and .claude/spikes/SITTING.md
// walks a person through the rest.

#include <ipt/ModuleContext.h>

#include "InputProbe.h"

#include "AIActionManager.h"
#include "AIArt.h"
#include "AIColor.h"
#include "AICommandManager.h"
#include "AICustomColor.h"
#include "AIDictionary.h"
#include "AIDocument.h"
#include "AIFileFormat.h"
#include "AIGradient.h"
#include "AILayer.h"
#include "AIMatchingArt.h"
#include "AIMdMemory.h"
#include "AIMenu.h"
#include "AINativeAction.h"
#include "AIObjectAction.h"
#include "AIPathStyle.h"
#include "AIPattern.h"
#include "AISwatchLibraries.h"
#include "AISwatchList.h"
#include "AIUndo.h"
#include "IAIFilePath.hpp"
#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace {

using ipt::Json;
using ipt::ModuleContext;

#ifdef _WIN32
constexpr char kSep = '\\';
#else
constexpr char kSep = '/';
#endif

constexpr const char* kMarkerTitle = "IPT S6 marker";
constexpr const char* kSubmenu = "Spikes";

// The sitting's steps, in the order .claude/spikes/SITTING.md gives them.
// "Next step" logs which one the person is on, so each event can be read
// against it; the position is kept across restarts.
const char* const kS1Steps[] = {
    "Canvas, one document",
    "Canvas, two documents tiled",
    "Layers panel, docked",
    "Layers panel, floating",
    "Layers panel, collapsed to an icon and opened from it",
    "Swatches panel, docked",
    "Swatches panel, floating",
    "Libraries panel, docked",
    "Libraries panel, floating",
    "Properties panel",
    "Color panel",
    "PowerToys Settings window",
    "Document Setup dialog",
    "Tools panel",
    "Layers panel, Essentials Classic workspace",
    "Canvas, after restarting Illustrator",
    "Layers panel, after restarting Illustrator",
};

const char* const kS4Steps[] = {
    "Library color clicked, fill active, object selected",
    "Library color clicked, stroke active, object selected",
    "Library color dragged onto an object",
    "Library gradient applied",
    "Library pattern applied",
    "Library graphic style applied",
    "Library character style applied to text",
    "Library graphic dragged into the document",
    "New Swatch button",
    "New Swatch from the Swatches panel menu",
    "Color dragged from the Color panel into the Swatches panel",
    "Add Selected Colors",
    "Add Used Colors",
    "Object > Pattern > Make",
    "Art dragged into the Swatches panel",
    "Swatch added from an open swatch library",
    "Swatches imported from another file",
    "Art with global colors pasted from another document",
    "Recolor Artwork, new color group saved",
    "Color Guide group saved",
};

const char* const kS5Steps[] = {
    "Cloud document saved",
    "Cloud document: copy written",
    "Cloud document saved with the marker probe on",
    "Typing in a text frame while a delayed copy is written",
    "Document Setup open while a delayed copy is written",
    "Data Recovery save with the marker probe on",
    "Save a Copy with the marker probe on",
};

struct StepList {
    const char* spike; // the log it writes to
    const char* key;   // where the position is kept
    const char* const* names;
    int count;
};
const StepList kSteps[] = {
    { "S1", "s1Step", kS1Steps, static_cast<int>(std::size(kS1Steps)) },
    { "S4", "s4Step", kS4Steps, static_cast<int>(std::size(kS4Steps)) },
    { "S5", "s5Step", kS5Steps, static_cast<int>(std::size(kS5Steps)) },
};
constexpr int kStepLists = static_cast<int>(std::size(kSteps));

double SteadyMs() {
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count() / 1000.0;
}

std::string LocalTime(const char* format) {
    const std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buffer[40];
    std::strftime(buffer, sizeof buffer, format, &local);
    return buffer;
}

std::string Utf8(const ai::UnicodeString& s) { return s.as_UTF8(); }
ai::UnicodeString Unicode(const std::string& s) { return ai::UnicodeString::FromUTF8(s); }

const char* ColorKind(AIColorTag kind) {
    switch (kind) {
    case kGrayColor: return "gray";
    case kFourColor: return "cmyk";
    case kPattern: return "pattern";
    case kCustomColor: return "custom";
    case kGradient: return "gradient";
    case kThreeColor: return "rgb";
    case kNoneColor: return "none";
    default: return "other";
    }
}

class SpikeProbes final : public ipt::IModule {
public:
    void Register(ModuleContext& ctx) override;
    void Enable(ModuleContext& ctx) override;
    void Disable(ModuleContext& ctx) override;
    void Shutdown(ModuleContext&) override { spike_input::Stop(); }

private:
    // --- Suites and the log ----------------------------------------------------
    struct Suites {
        AIMenuSuite* menu = nullptr;
        AILayerSuite* layer = nullptr;
        AIDocumentSuite* document = nullptr;
        AISwatchListSuite* swatchList = nullptr;
        AISwatchGroupSuite* swatchGroup = nullptr;
        AICustomColorSuite* customColor = nullptr;
        AIGradientSuite* gradient = nullptr;
        AIPatternSuite* pattern = nullptr;
        AIPathStyleSuite* pathStyle = nullptr;
        AIUndoSuite* undo = nullptr;
        AICommandManagerSuite* command = nullptr;
        AIActionManagerSuite* action = nullptr;
        AIArtSuite* art = nullptr;
        AIDictionarySuite* dictionary = nullptr;
        AIDictionaryIteratorSuite* iterator = nullptr;
        AISwatchLibrariesSuite* libraries = nullptr;
        AIMatchingArtSuite* matching = nullptr;
        AIMdMemorySuite* memory = nullptr;
    };
    void AcquireSuites(ModuleContext& ctx);
    void Write(const char* spike, Json record);
    std::string LogFile(const char* spike) const { return logDir_ + kSep + spike + "-" + LocalTime("%Y-%m-%d") + ".jsonl"; }
    bool Modified();

    // --- S1 ---------------------------------------------------------------------
    void S1Toggle();
    void S1Flush();

    // --- The sitting's steps -------------------------------------------------------
    void Step(int list, int delta);
    Json StepJson(int list) const {
        const int at = step_[list];
        return Json{ { "step", at + 1 }, { "stepName", at >= 0 ? kSteps[list].names[at] : "" } };
    }

    // --- S2 ---------------------------------------------------------------------
    Json S2DumpMenus();
    Json S2RunCommand(const std::string& name, const std::string& way);
    Json S2CommandInfo(const Json& names);
    void S2StartWindowBench(const std::string& window, int count);
    void S2OpenNext();
    Json S2WindowReady(const Json& params);

    // --- S4 ---------------------------------------------------------------------
    struct SwatchInfo {
        std::string name, group, kind, definition;
        bool global = false, spot = false;
        double tint = 0;
        Json keys = Json::array(); // dictionary keys on a pattern's art
        Json ToJson() const {
            return Json{ { "name", name }, { "group", group }, { "kind", kind }, { "definition", definition },
                         { "global", global }, { "spot", spot }, { "tint", tint }, { "keys", keys } };
        }
        bool operator==(const SwatchInfo& o) const {
            return name == o.name && group == o.group && kind == o.kind && definition == o.definition &&
                   global == o.global && spot == o.spot && tint == o.tint;
        }
    };
    std::vector<SwatchInfo> S4ReadSwatches();
    std::string DescribeColor(const AIColor& color, SwatchInfo* info);
    void S4OnNotice(const ipt::Notice& notice);
    Json S4Selection();
    Json S4RemoveSwatch(const Json& params);
    Json S4MakePattern(const std::string& name);

    Json DictionaryKeys(AIArtHandle art);

    // --- S5 ---------------------------------------------------------------------
    std::string S5CopyPath();
    Json S5WriteCopy(const std::string& path, const std::string& how);

    // --- S6 ---------------------------------------------------------------------
    AILayerHandle FindMarker();
    AILayerHandle InsertMarker();
    void SetUndoKind(const std::string& mode);
    void S6OnWrite(bool pre, const ipt::Notice& notice);
    void S6OnLayerChange(const ipt::Notice& notice);
    void S6KeepLast();
    Json S6Edit(const Json& params);
    Json S6Stats();

    void OnNotice(const ipt::Notice& notice);

    ModuleContext* ctx_ = nullptr;
    Suites s_;
    std::string logDir_;

    // S1
    bool s1On_ = false;
    int step_[kStepLists] = { -1, -1, -1 };
    ipt::TaskId s1Flush_ = 0;

    // S2
    struct WindowRun {
        std::string window;
        int remaining = 0;
        int index = 0;
        double openedAt = 0;
        bool waiting = false; // an open was asked for and has not reported
        std::vector<Json> times;
    } bench_;
    bool shortcutRan_[3] = {};

    // S4
    bool s4On_ = false;
    std::vector<SwatchInfo> s4Known_;
    Json s4Selection_ = Json::object(); // the selection's paint before the change
    std::deque<std::pair<double, std::string>> commands_;

    // S6
    std::string markerMode_ = "off"; // off, insertInPre, stripInPre
    bool markerStripped_ = false;
    bool logNotices_ = false;
    bool keepLast_ = false;
    std::string keepMode_ = "silent";
    std::string keepHow_ = "reinsert";
    int s6MoveErrors_ = 0;
    int s6Triggers_ = 0, s6Edits_ = 0, s6Moves_ = 0;
};

// =============================================================================

void SpikeProbes::AcquireSuites(ModuleContext& ctx) {
    auto& h = ctx.Host();
    s_.menu = h.Get<AIMenuSuite>(kAIMenuSuite, kAIMenuSuiteVersion);
    s_.layer = h.Get<AILayerSuite>(kAILayerSuite, kAILayerSuiteVersion);
    s_.document = h.Get<AIDocumentSuite>(kAIDocumentSuite, kAIDocumentSuiteVersion);
    s_.swatchList = h.Get<AISwatchListSuite>(kAISwatchListSuite, kAISwatchListSuiteVersion);
    s_.swatchGroup = h.Get<AISwatchGroupSuite>(kAISwatchGroupSuite, kAISwatchGroupSuiteVersion);
    s_.customColor = h.Get<AICustomColorSuite>(kAICustomColorSuite, kAICustomColorSuiteVersion);
    s_.gradient = h.Get<AIGradientSuite>(kAIGradientSuite, kAIGradientSuiteVersion);
    s_.pattern = h.Get<AIPatternSuite>(kAIPatternSuite, kAIPatternSuiteVersion);
    s_.pathStyle = h.Get<AIPathStyleSuite>(kAIPathStyleSuite, kAIPathStyleSuiteVersion);
    s_.undo = h.Get<AIUndoSuite>(kAIUndoSuite, kAIUndoSuiteVersion);
    s_.command = h.Get<AICommandManagerSuite>(kAICommandManagerSuite, kAICommandManagerSuiteVersion);
    s_.action = h.Get<AIActionManagerSuite>(kAIActionManagerSuite, kAIActionManagerSuiteVersion);
    s_.art = h.Get<AIArtSuite>(kAIArtSuite, kAIArtSuiteVersion);
    s_.dictionary = h.Get<AIDictionarySuite>(kAIDictionarySuite, kAIDictionarySuiteVersion);
    s_.iterator = h.Get<AIDictionaryIteratorSuite>(kAIDictionaryIteratorSuite, kAIDictionaryIteratorSuiteVersion);
    s_.libraries = h.Get<AISwatchLibrariesSuite>(kAISwatchLibrariesSuite, kAISwatchLibrariesSuiteVersion);
    s_.matching = h.Get<AIMatchingArtSuite>(kAIMatchingArtSuite, kAIMatchingArtSuiteVersion);
    s_.memory = h.Get<AIMdMemorySuite>(kAIMdMemorySuite, kAIMdMemorySuiteVersion);
}

void SpikeProbes::Write(const char* spike, Json record) {
    if (!ctx_ || logDir_.empty()) return;
    record["t"] = LocalTime("%Y-%m-%dT%H:%M:%S");
    record["ms"] = SteadyMs();
    ctx_->Platform().AppendText(LogFile(spike), record.dump() + "\n");
}

bool SpikeProbes::Modified() {
    AIBoolean modified = false;
    if (!s_.document || s_.document->GetDocumentModified(&modified) != kNoErr) return false;
    return modified;
}

// =============================================================================
// Register: menus, notifiers and bridge methods

void SpikeProbes::Register(ModuleContext& ctx) {
    ctx_ = &ctx;
    using ipt::MenuAnchor;
    using ipt::MenuState;
    auto& menus = ctx.Menus();
    const auto item = [&](const char* id, const char* label, std::function<void()> run,
                          std::function<void(MenuState&)> update = {}, std::vector<std::string> keys = {},
                          MenuAnchor anchor = MenuAnchor::PowerToysSubmenu) {
        menus.Add({ id, anchor, label, anchor == MenuAnchor::PowerToysSubmenu ? kSubmenu : "", std::move(run),
                    std::move(update), std::move(keys) });
    };

    item("spike-probes.s1-toggle", "S1: Start logging pointer and wheel", [this] { S1Toggle(); },
         [this](MenuState& s) { s.label = s1On_ ? "S1: Stop logging pointer and wheel" : "S1: Start logging pointer and wheel"; });
    for (int list = 0; list < kStepLists; ++list) {
        const StepList& steps = kSteps[list];
        const std::string spike = steps.spike;
        const std::string lower = "s" + spike.substr(1);
        const auto id = [&](const char* suffix) { return "spike-probes." + lower + suffix; };
        menus.Add({ id("-next"), MenuAnchor::PowerToysSubmenu, spike + ": Next step", kSubmenu, [this, list] { Step(list, 1); },
                    [this, list, spike](MenuState& s) {
                        const StepList& l = kSteps[list];
                        const int next = step_[list] + 1;
                        s.enabled = next < l.count;
                        s.label = next < l.count ? spike + ": Next step (" + std::to_string(next + 1) + " of " +
                                                       std::to_string(l.count) + ": " + l.names[next] + ")"
                                                 : spike + ": Steps done";
                    } });
        menus.Add({ id("-back"), MenuAnchor::PowerToysSubmenu, spike + ": Back one step", kSubmenu, [this, list] { Step(list, -1); },
                    [this, list, spike](MenuState& s) {
                        const int back = step_[list] - 1;
                        s.enabled = step_[list] >= 0;
                        s.label = back >= 0 ? spike + ": Back one step (to " + std::to_string(back + 1) + ": " +
                                                  kSteps[list].names[back] + ")"
                                            : spike + ": Back to the start";
                    } });
    }
    item("spike-probes.s2-dump", "S2: Dump the menus", [this] { S2DumpMenus(); });
    // Default keys on items in a plug-in submenu and in a native group, to see
    // which hold (the SDK notes that plug-in submenus take no modified keys).
    // An item is checked once it has run since Illustrator started, the only
    // sign a person sees; the log tells keys from a click by the held keys.
    const auto pressed = [this](int probe, const char* which) {
        return [this, probe, which] {
            shortcutRan_[probe] = true;
            Write("S2", Json{ { "event", "shortcutProbe" }, { "item", which }, { "held", spike_input::HeldModifiers() } });
            ctx_->Log().Info(std::string("S2 shortcut probe ran: ") + which);
        };
    };
    const auto ran = [this](int probe) { return [this, probe](MenuState& s) { s.checked = shortcutRan_[probe]; }; };
    item("spike-probes.s2-shortcut-a", "S2: Shortcut probe A", pressed(0, "A: submenu, Ctrl+Alt+Shift+9"), ran(0),
         { "Ctrl", "Alt", "Shift", "9" });
    item("spike-probes.s2-shortcut-b", "S2: Shortcut probe B", pressed(1, "B: submenu, Ctrl+Shift+2"), ran(1),
         { "Ctrl", "Shift", "2" });
    item("spike-probes.s2-shortcut-c", "S2: Shortcut probe C", pressed(2, "C: Preferences group, Ctrl+Alt+Shift+0"), ran(2),
         { "Ctrl", "Alt", "Shift", "0" }, MenuAnchor::PreferencesGroup);
    item("spike-probes.s4-toggle", "S4: Start logging swatches", [this] {
        s4On_ = !s4On_;
        if (s4On_) {
            s4Known_ = S4ReadSwatches();
            s4Selection_ = S4Selection();
        }
        Write("S4", Json{ { "event", s4On_ ? "start" : "stop" }, { "swatches", s4Known_.size() } });
    }, [this](MenuState& s) { s.label = s4On_ ? "S4: Stop logging swatches" : "S4: Start logging swatches"; });
    const auto hasDocument = [this](MenuState& s) { s.enabled = ctx_->Docs().HasActive(); };
    item("spike-probes.s5-copy", "S5: Write a copy of this document", [this] {
        Json record = StepJson(2);
        record["event"] = "menuCopy";
        record["result"] = S5WriteCopy(S5CopyPath(), "write");
        Write("S5", std::move(record));
    }, hasDocument);
    // For the sitting: a copy written by a timer while the person is typing
    // in a text frame or has a dialog open.
    item("spike-probes.s5-copy-later", "S5: Write a copy in 10 seconds", [this] {
        Write("S5", Json{ { "event", "delayedCopyArmed" } });
        ctx_->Tasks().After(10000, [this] {
            Json result;
            try {
                result = S5WriteCopy(S5CopyPath(), "write");
            } catch (const std::exception& e) {
                result = Json{ { "exception", e.what() } };
            }
            Json record = StepJson(2);
            record["event"] = "delayedCopy";
            record["result"] = result;
            Write("S5", std::move(record));
        });
    }, hasDocument);
    // For the sitting's save kinds that no script can reach (cloud saves,
    // Data Recovery, Save a Copy): the marker added and removed in the write
    // notifiers, as the S6 driver does.
    item("spike-probes.s6-marker", "S6: Start the marker in write notifiers", [this] {
        markerMode_ = markerMode_ == "insertInPre" ? "off" : "insertInPre";
        Write("S6", Json{ { "event", "markerMode" }, { "mode", markerMode_ } });
    }, [this](MenuState& s) {
        s.label = markerMode_ == "insertInPre" ? "S6: Stop the marker in write notifiers" : "S6: Start the marker in write notifiers";
    });

    // Every notifier any probe reads.
    for (const char* name : {
             ipt::notifiers::SwatchListChanged, "AI Swatch List Changed Internally Notifier", "AI Create New Swatch Notifier",
             "AI Delete Selected Swatch Notifier", "AI Doc Swatches Selection Changed Notifier",
             "AI Swatch Library Changed Notifier", "AI Swatch Replace Color Notifier",
             ipt::notifiers::DocumentWritePreprocess, ipt::notifiers::DocumentWritePostprocess,
             ipt::notifiers::DocumentSaved, "AI Document Write On Disk Complete Notifier",
             "AI Document Write Copy On Disk Complete Notifier", ipt::notifiers::LayerSet, ipt::notifiers::LayerDeletion,
             ipt::notifiers::LayerOptions, ipt::notifiers::LayerListChanged, ipt::notifiers::ArtSelectionChanged,
             ipt::notifiers::ArtPropertiesChanged, ipt::notifiers::BeforeUndo, ipt::notifiers::AfterUndo,
             ipt::notifiers::BeforeRedo, ipt::notifiers::AfterRedo, "AI Undo New Transaction Notifier",
             ipt::notifiers::DocumentChanged, ipt::notifiers::DocumentOpened, ipt::notifiers::DocumentClosed,
             "AI Command Notifier: After Paste", "AI Command Notifier: After Paste in Front",
             "AI Command Notifier: After Paste in Back", "AI Command Notifier: After Paste in Place",
             "AI Command Notifier: After AI Place", "AI Command Notifier: After Define Pattern Menu Item",
             "AI Command Notifier: After Recolor Art Dialog", "AI Command Notifier: After Adobe Harmony Palette",
             "AI Command Notifier: After Adobe Swatches Menu Item" }) {
        ctx.Notifiers().Subscribe(name, [this](const ipt::Notice& n) { OnNotice(n); });
    }

    auto& bridge = ctx.Bridge();
    bridge.Handle("spike-probes.status", [this](const Json&) {
        return Json{ { "s1", s1On_ }, { "steps", { step_[0], step_[1], step_[2] } }, { "s4", s4On_ }, { "markerMode", markerMode_ },
                     { "keepLast", keepLast_ }, { "logNotices", logNotices_ }, { "logDir", logDir_ } };
    });
    bridge.Handle("spike-probes.s2.dumpMenus", [this](const Json&) { return S2DumpMenus(); });
    bridge.Handle("spike-probes.s2.commandInfo", [this](const Json& p) { return S2CommandInfo(p.at("names")); },
                  Json{ { "names", "array" } });
    bridge.Handle("spike-probes.s2.runCommand", [this](const Json& p) {
        return S2RunCommand(p.at("name").get<std::string>(), p.at("way").get<std::string>());
    }, Json{ { "name", "string" }, { "way", "string" } });
    bridge.Handle("spike-probes.s2.windowBench", [this](const Json& p) {
        S2StartWindowBench(p.at("window").get<std::string>(), p.at("count").get<int>());
        return Json{ { "started", true } };
    }, Json{ { "window", "string" }, { "count", "integer" } });
    bridge.Handle("spike-probes.s2.windowReady", [this](const Json& p) { return S2WindowReady(p); },
                  Json{ { "extension", "string" }, { "pageMs?", "number" } });
    bridge.Handle("spike-probes.s2.windowResults", [this](const Json&) {
        return Json{ { "window", bench_.window }, { "remaining", bench_.remaining }, { "times", bench_.times } };
    });
    bridge.Handle("spike-probes.s4.setLogging", [this](const Json& p) {
        s4On_ = p.at("on").get<bool>();
        if (s4On_) {
            s4Known_ = S4ReadSwatches();
            s4Selection_ = S4Selection();
        }
        return Json{ { "on", s4On_ }, { "swatches", s4Known_.size() } };
    }, Json{ { "on", "boolean" } });
    bridge.Handle("spike-probes.s4.listSwatches", [this](const Json&) {
        Json list = Json::array();
        for (const auto& s : S4ReadSwatches()) list.push_back(s.ToJson());
        return Json{ { "swatches", list } };
    });
    // A pattern swatch from the selected art, which the scripting DOM cannot
    // make (its patterns.add() gives an empty pattern).
    bridge.Handle("spike-probes.s4.makePattern", [this](const Json& p) { return S4MakePattern(p.at("name").get<std::string>()); },
                  Json{ { "name", "string" } });
    bridge.Handle("spike-probes.s4.removeSwatch", [this](const Json& p) { return S4RemoveSwatch(p); },
                  Json{ { "name", "string" }, { "deleteCustomColor", "boolean" } });
    // how: "write" (WriteDocument), "saveCopy" (WriteDocumentWithOptions
    // with the save-a-copy flag) or "batch" (that, plus the batch export flag,
    // which the SDK says keeps exported files out of Recent Files).
    bridge.Handle("spike-probes.s5.writeCopy", [this](const Json& p) {
        return S5WriteCopy(p.at("path").get<std::string>(), p.value("how", std::string("write")));
    }, Json{ { "path", "string" }, { "how?", "string" } });
    bridge.Handle("spike-probes.s6.setMarkerMode", [this](const Json& p) {
        markerMode_ = p.at("mode").get<std::string>();
        markerStripped_ = false;
        return Json{ { "mode", markerMode_ } };
    }, Json{ { "mode", "string" } });
    bridge.Handle("spike-probes.s6.setLogNotices", [this](const Json& p) {
        logNotices_ = p.at("on").get<bool>();
        return Json{ { "on", logNotices_ } };
    }, Json{ { "on", "boolean" } });
    // mode: the undo kind of each keep-last edit (standard, silent, append).
    // how: "reinsert" deletes the marker and inserts a new one last; "move"
    // reorders the marker's layer group below the last layer's.
    bridge.Handle("spike-probes.s6.setKeepLast", [this](const Json& p) {
        keepLast_ = p.at("on").get<bool>();
        keepMode_ = p.value("mode", std::string("silent"));
        keepHow_ = p.value("how", std::string("reinsert"));
        if (keepHow_ != "reinsert" && keepHow_ != "move") throw ipt::MethodError("invalid", "how must be reinsert or move", "how");
        s6Triggers_ = s6Edits_ = s6Moves_ = s6MoveErrors_ = 0;
        return Json{ { "on", keepLast_ }, { "mode", keepMode_ }, { "how", keepHow_ } };
    }, Json{ { "on", "boolean" }, { "mode?", "string" }, { "how?", "string" } });
    bridge.Handle("spike-probes.s6.edit", [this](const Json& p) { return S6Edit(p); },
                  Json{ { "mode", "string" }, { "deferred", "boolean" }, { "title", "string" } });
    bridge.Handle("spike-probes.s6.marker", [this](const Json& p) {
        const std::string action = p.at("action").get<std::string>();
        Json out{ { "action", action } };
        ctx_->Edits().Run("PowerToys: S6 marker", [&] {
            if (action == "insert" && !FindMarker()) InsertMarker();
            if (action == "remove") {
                if (AILayerHandle m = FindMarker()) s_.layer->DeleteLayer(m);
            }
        });
        out["present"] = FindMarker() != nullptr;
        return out;
    }, Json{ { "action", "string" } });
    bridge.Handle("spike-probes.s6.stats", [this](const Json&) { return S6Stats(); });
    bridge.Handle("spike-probes.modified", [this](const Json&) { return Json{ { "modified", Modified() } }; });
    // A label in a spike's log, so a driver can mark where each step starts.
    bridge.Handle("spike-probes.mark", [this](const Json& p) {
        const std::string spike = p.at("spike").get<std::string>();
        if (spike.size() != 2 || spike[0] != 'S' || spike[1] < '1' || spike[1] > '6') {
            throw ipt::MethodError("invalid", "spike must be S1 to S6", "spike");
        }
        Write(spike.c_str(), Json{ { "event", "mark" }, { "text", p.at("text") } });
        return Json{ { "marked", true } };
    }, Json{ { "spike", "string" }, { "text", "string" } });
}

void SpikeProbes::Enable(ModuleContext& ctx) {
    ctx_ = &ctx;
    AcquireSuites(ctx);
    logDir_ = ctx.Platform().FolderPath(ipt::Folder::Logs) + kSep + "spikes";
    ctx.Platform().CreateFolder(logDir_);
    for (int list = 0; list < kStepLists; ++list) {
        step_[list] = std::clamp(ctx.State().Get<int>(kSteps[list].key, -1), -1, kSteps[list].count - 1);
    }
    Write("probe", Json{ { "event", "enabled" }, { "host", ctx.Host().Version() } });
    ctx.Status().Ok("Spike build: probes under Window > PowerToys > Spikes");
}

void SpikeProbes::Disable(ModuleContext&) {
    spike_input::Stop();
    s1On_ = false;
    s4On_ = false;
    keepLast_ = false;
    markerMode_ = "off";
}

void SpikeProbes::OnNotice(const ipt::Notice& n) {
    const std::string name(n.name);
    if (name.rfind("AI Command Notifier: After ", 0) == 0) {
        commands_.push_back({ SteadyMs(), name.substr(27) });
        while (commands_.size() > 20) commands_.pop_front();
    }
    if (logNotices_) {
        Write("S6", Json{ { "event", "notice" }, { "name", name }, { "selfInflicted", n.selfInflicted },
                          { "duringUndo", n.duringUndo }, { "document", n.document }, { "modified", Modified() } });
    }
    if (name.find("Swatch") != std::string::npos) S4OnNotice(n);
    else if (s4On_ && name == ipt::notifiers::ArtSelectionChanged) s4Selection_ = S4Selection();
    if (name == ipt::notifiers::DocumentWritePreprocess) S6OnWrite(true, n);
    if (name == ipt::notifiers::DocumentWritePostprocess) S6OnWrite(false, n);
    if (name == ipt::notifiers::LayerSet || name == ipt::notifiers::LayerDeletion || name == ipt::notifiers::LayerOptions) {
        S6OnLayerChange(n);
    }
}

// =============================================================================
// S1: the window under the pointer

void SpikeProbes::S1Toggle() {
    if (s1On_) {
        spike_input::Stop();
        S1Flush();
        if (s1Flush_) ctx_->Tasks().Cancel(s1Flush_);
        s1Flush_ = 0;
        s1On_ = false;
        Write("S1", Json{ { "event", "stop" } });
        return;
    }
    s1On_ = spike_input::Start();
    Json record = StepJson(0);
    record["event"] = s1On_ ? "start" : "startFailed";
    Write("S1", std::move(record));
    if (s1On_) s1Flush_ = ctx_->Tasks().Every(500, [this] { S1Flush(); });
}

void SpikeProbes::S1Flush() {
    const Json step = StepJson(0);
    for (auto& event : spike_input::Drain()) {
        event.update(step);
        Write("S1", std::move(event));
    }
}

void SpikeProbes::Step(int list, int delta) {
    const StepList& steps = kSteps[list];
    if (list == 0) S1Flush(); // pending events belong to the step they happened in
    step_[list] = std::clamp(step_[list] + delta, -1, steps.count - 1);
    ctx_->State().Write(steps.key, step_[list]);
    Json record = StepJson(list);
    record["event"] = delta > 0 ? "nextStep" : "backStep";
    Write(steps.spike, std::move(record));
}

// =============================================================================
// S2: menus, default shortcuts, window open times

Json SpikeProbes::S2DumpMenus() {
    ai::int32 count = 0;
    if (!s_.menu || s_.menu->CountMenuItems(&count) != kNoErr) return Json{ { "error", "CountMenuItems failed" } };
    int written = 0;
    for (ai::int32 i = 0; i < count; ++i) {
        AIMenuItemHandle item = nullptr;
        if (s_.menu->GetNthMenuItem(i, &item) != kNoErr || !item) continue;
        ai::UnicodeString text;
        s_.menu->GetItemText(item, text);
        AIMenuGroup group = nullptr;
        const char* groupName = nullptr;
        if (s_.menu->GetItemMenuGroup(item, &group) == kNoErr && group) s_.menu->GetMenuGroupName(group, &groupName);
        ai::int16 cmdChar = 0, modifiers = 0;
        s_.menu->GetItemCmd(item, &cmdChar, &modifiers);
        const char* key = nullptr;
        s_.menu->GetMenuItemKeyboardShortcutDictionaryKey(item, &key);
        ASBoolean enabled = false;
        AIBoolean checked = false;
        s_.menu->IsItemEnabled(item, &enabled);
        s_.menu->IsItemChecked(item, &checked);
        Write("S2", Json{ { "event", "menuItem" }, { "index", i }, { "text", Utf8(text) },
                          { "group", groupName ? groupName : "" }, { "shortcutKey", key ? key : "" },
                          { "cmdChar", cmdChar }, { "modifiers", modifiers }, { "enabled", static_cast<bool>(enabled) },
                          { "checked", static_cast<bool>(checked) } });
        ++written;
    }
    Write("S2", Json{ { "event", "menuDump" }, { "count", count }, { "written", written } });
    return Json{ { "count", count }, { "written", written }, { "file", LogFile("S2") } };
}

// Runs a native command by its executeMenuCommand name, from C++: "invoke"
// through AIMenuSuite::InvokeMenuAction, "action" by playing the command
// manager's action event.
Json SpikeProbes::S2RunCommand(const std::string& name, const std::string& way) {
    if (!s_.command) throw ipt::MethodError("unavailable", "AICommandManagerSuite was not acquired.");
    AICommandID id = 0;
    const AIErr lookup = s_.command->GetCommandIDFromName(name.c_str(), &id);
    Json out{ { "name", name }, { "way", way }, { "lookupError", lookup }, { "commandId", id } };
    if (lookup != kNoErr || id == 0) return out;
    const double start = SteadyMs();
    AIErr error = kNoErr;
    if (way == "invoke") {
        error = s_.menu ? s_.menu->InvokeMenuAction(id) : kBadParameterErr;
    } else if (way == "action") {
        if (!s_.action) throw ipt::MethodError("unavailable", "AIActionManagerSuite was not acquired.");
        // As a recorded action stores a menu item: its name ('itnm'), its
        // label ('lcnm') and its id.
        ai::UnicodeString label;
        s_.command->GetCommandLocalizedName(id, label);
        AIActionParamValueRef params = nullptr;
        error = s_.action->AINewActionParamValue(&params);
        if (!error) error = s_.action->AIActionSetStringUS(params, 'itnm', Unicode(name));
        if (!error) error = s_.action->AIActionSetStringUS(params, 'lcnm', label);
        if (!error) error = s_.action->AIActionSetInteger(params, kAIDoMenuCommandIdKey, static_cast<ai::int32>(id));
        if (!error) error = s_.action->PlayActionEvent(kAIDoMenuCommandAction, kDialogOff, params);
        if (params) s_.action->AIDeleteActionParamValue(params);
    } else {
        throw ipt::MethodError("invalid", "way must be invoke or action", "way");
    }
    out["error"] = error;
    out["ms"] = SteadyMs() - start;
    return out;
}

// The command manager's id and display label for each executeMenuCommand name.
Json SpikeProbes::S2CommandInfo(const Json& names) {
    if (!s_.command) throw ipt::MethodError("unavailable", "AICommandManagerSuite was not acquired.");
    Json out = Json::array();
    for (const auto& n : names) {
        if (!n.is_string()) continue;
        const std::string name = n.get<std::string>();
        AICommandID id = 0;
        const AIErr lookup = s_.command->GetCommandIDFromName(name.c_str(), &id);
        Json row{ { "name", name }, { "lookupError", lookup }, { "commandId", id } };
        if (lookup == kNoErr && id) {
            ai::UnicodeString label;
            if (s_.command->GetCommandLocalizedName(id, label) == kNoErr) row["label"] = Utf8(label);
        }
        out.push_back(std::move(row));
    }
    return Json{ { "commands", out } };
}

void SpikeProbes::S2StartWindowBench(const std::string& window, int count) {
    bench_ = WindowRun{};
    bench_.window = window;
    bench_.remaining = count;
    Write("S2", Json{ { "event", "windowBench" }, { "window", window }, { "count", count } });
    S2OpenNext();
}

void SpikeProbes::S2OpenNext() {
    if (bench_.remaining <= 0) {
        Write("S2", Json{ { "event", "windowBenchDone" }, { "window", bench_.window }, { "times", bench_.times } });
        return;
    }
    --bench_.remaining;
    bench_.openedAt = SteadyMs();
    bench_.waiting = true;
    std::string error;
    if (!ctx_->Bridge().OpenWindow(bench_.window, &error)) {
        Write("S2", Json{ { "event", "windowOpenFailed" }, { "error", error } });
        bench_.remaining = 0;
        bench_.waiting = false;
    }
}

Json SpikeProbes::S2WindowReady(const Json& params) {
    // Opened outside a series (S3 keeps one open as a second extension).
    if (!bench_.waiting) {
        Write("S2", Json{ { "event", "windowReadyOutsideSeries" }, { "extension", params.at("extension") } });
        return Json{ { "close", false } };
    }
    bench_.waiting = false;
    const double ms = SteadyMs() - bench_.openedAt;
    Json row{ { "run", ++bench_.index }, { "openToReadyMs", ms }, { "pageMs", params.value("pageMs", 0.0) },
              { "extension", params.at("extension") } };
    bench_.times.push_back(row);
    Write("S2", Json{ { "event", "windowReady" }, { "row", row } });
    // The page closes itself; the next open waits for that to settle.
    if (bench_.remaining > 0) ctx_->Tasks().After(700, [this] { S2OpenNext(); });
    else Write("S2", Json{ { "event", "windowBenchDone" }, { "window", bench_.window }, { "times", bench_.times } });
    return Json{ { "close", true } };
}

// =============================================================================
// S4: where swatches come from, and what removing them does

std::string SpikeProbes::DescribeColor(const AIColor& color, SwatchInfo* info) {
    char buffer[160];
    switch (color.kind) {
    case kGrayColor:
        std::snprintf(buffer, sizeof buffer, "gray %.4f", color.c.g.gray);
        return buffer;
    case kFourColor:
        std::snprintf(buffer, sizeof buffer, "cmyk %.4f %.4f %.4f %.4f", color.c.f.cyan, color.c.f.magenta,
                      color.c.f.yellow, color.c.f.black);
        return buffer;
    case kThreeColor:
        std::snprintf(buffer, sizeof buffer, "rgb %.4f %.4f %.4f", color.c.rgb.red, color.c.rgb.green, color.c.rgb.blue);
        return buffer;
    case kCustomColor: {
        ai::UnicodeString name;
        AICustomColor custom{};
        std::string out = "custom";
        if (s_.customColor && color.c.c.color) {
            s_.customColor->GetCustomColorName(color.c.c.color, name);
            if (s_.customColor->GetCustomColor(color.c.c.color, &custom) == kNoErr && info) {
                info->spot = (custom.flag & kCustomSpotColor) != 0;
                info->global = true;
            }
            out += " \"" + Utf8(name) + "\"";
        }
        if (info) info->tint = color.c.c.tint;
        return out;
    }
    case kGradient: {
        ai::UnicodeString name;
        if (s_.gradient && color.c.b.gradient) s_.gradient->GetGradientName(color.c.b.gradient, name);
        return "gradient \"" + Utf8(name) + "\"";
    }
    case kPattern: {
        ai::UnicodeString name;
        if (s_.pattern && color.c.p.pattern) s_.pattern->GetPatternName(color.c.p.pattern, name);
        return "pattern \"" + Utf8(name) + "\"";
    }
    default:
        return ColorKind(color.kind);
    }
}

std::vector<SpikeProbes::SwatchInfo> SpikeProbes::S4ReadSwatches() {
    std::vector<SwatchInfo> out;
    if (!s_.swatchList || !ctx_->Docs().HasActive()) return out;
    AISwatchListRef list = nullptr;
    if (s_.swatchList->GetSwatchList(nullptr, &list) != kNoErr || !list) return out;

    std::map<AISwatchRef, std::string> groups;
    if (s_.swatchGroup) {
        const ai::int32 groupCount = s_.swatchGroup->CountSwatchGroups(list);
        for (ai::int32 g = 0; g < groupCount; ++g) {
            AISwatchGroupRef group = s_.swatchGroup->GetNthSwatchGroup(list, g);
            if (!group) continue;
            ai::UnicodeString groupName;
            s_.swatchGroup->GetSwatchGroupName(group, groupName);
            const ai::int32 n = s_.swatchGroup->CountSwatches(group);
            for (ai::int32 i = 0; i < n; ++i) groups[s_.swatchGroup->GetNthSwatch(group, i)] = Utf8(groupName);
        }
    }
    const ai::int32 count = s_.swatchList->CountSwatches(list);
    for (ai::int32 i = 0; i < count; ++i) {
        AISwatchRef swatch = s_.swatchList->GetNthSwatch(list, i);
        if (!swatch) continue;
        SwatchInfo info;
        ai::UnicodeString name;
        s_.swatchList->GetSwatchName(swatch, name);
        info.name = Utf8(name);
        AIColor color{};
        if (s_.swatchList->GetAIColor(swatch, &color) == kNoErr) {
            info.kind = ColorKind(color.kind);
            info.definition = DescribeColor(color, &info);
        }
        if (const auto it = groups.find(swatch); it != groups.end()) info.group = it->second;
        if (color.kind == kPattern && s_.pattern && color.c.p.pattern) {
            AIArtHandle art = nullptr;
            if (s_.pattern->GetPatternArt(color.c.p.pattern, &art) == kNoErr && art) info.keys = DictionaryKeys(art);
        }
        out.push_back(std::move(info));
    }
    return out;
}

Json SpikeProbes::DictionaryKeys(AIArtHandle art) {
    Json keys = Json::array();
    if (!s_.art || !s_.dictionary || !s_.iterator) return keys;
    if (!s_.art->HasDictionary(art)) return keys;
    AIDictionaryRef dict = nullptr;
    if (s_.art->GetDictionary(art, &dict) != kNoErr || !dict) return keys;
    AIDictionaryIterator it = nullptr;
    if (s_.dictionary->Begin(dict, &it) == kNoErr && it) {
        for (; !s_.iterator->AtEnd(it); s_.iterator->Next(it)) {
            const char* key = s_.dictionary->GetKeyString(s_.iterator->GetKey(it));
            if (key) keys.push_back(key);
        }
        s_.iterator->Release(it);
    }
    s_.dictionary->Release(dict);
    return keys;
}

Json SpikeProbes::S4Selection() {
    Json out = Json::object();
    if (!s_.pathStyle) return out;
    AIPathStyle style{};
    AIPathStyleMap map{};
    AIBoolean advanced = false;
    if (s_.pathStyle->GetCurrentPathStyle(&style, &map, nullptr, &advanced) != kNoErr) return out;
    out["fill"] = style.fillPaint ? DescribeColor(style.fill.color, nullptr) : "none";
    out["stroke"] = style.strokePaint ? DescribeColor(style.stroke.color, nullptr) : "none";
    return out;
}

void SpikeProbes::S4OnNotice(const ipt::Notice& notice) {
    if (!s4On_) return;
    const auto now = S4ReadSwatches();
    Json added = Json::array(), removed = Json::array(), changed = Json::array();
    for (const auto& s : now) {
        const auto it = std::find_if(s4Known_.begin(), s4Known_.end(), [&](const SwatchInfo& k) { return k.name == s.name; });
        if (it == s4Known_.end()) added.push_back(s.ToJson());
        else if (!(*it == s)) changed.push_back(Json{ { "before", it->ToJson() }, { "after", s.ToJson() } });
    }
    for (const auto& k : s4Known_) {
        if (std::none_of(now.begin(), now.end(), [&](const SwatchInfo& s) { return s.name == k.name; })) removed.push_back(k.ToJson());
    }
    Json recentCommands = Json::array();
    const double t = SteadyMs();
    for (const auto& [at, command] : commands_) {
        if (t - at < 2000) recentCommands.push_back(Json{ { "command", command }, { "agoMs", t - at } });
    }
    ai::int32 openLibraries = -1;
    if (s_.libraries) s_.libraries->CountLibraries(&openLibraries);
    Write("S4", Json{ { "event", "swatches" }, { "step", step_[1] + 1 }, { "notifier", std::string(notice.name) }, { "selfInflicted", notice.selfInflicted },
                      { "duringUndo", notice.duringUndo }, { "added", added }, { "removed", removed }, { "changed", changed },
                      { "count", now.size() }, { "pointer", spike_input::Recent(10) }, { "commands", recentCommands },
                      { "selection", S4Selection() }, { "selectionBefore", s4Selection_ },
                      { "openSwatchLibraries", openLibraries } });
    s4Known_ = now;
    s4Selection_ = S4Selection();
}

Json SpikeProbes::S4RemoveSwatch(const Json& params) {
    const std::string wanted = params.at("name").get<std::string>();
    const bool deleteCustom = params.at("deleteCustomColor").get<bool>();
    AISwatchListRef list = nullptr;
    if (!s_.swatchList || s_.swatchList->GetSwatchList(nullptr, &list) != kNoErr || !list) {
        throw ipt::MethodError("unavailable", "No swatch list: is a document open?");
    }
    AISwatchRef found = nullptr;
    const ai::int32 count = s_.swatchList->CountSwatches(list);
    for (ai::int32 i = 0; i < count && !found; ++i) {
        AISwatchRef swatch = s_.swatchList->GetNthSwatch(list, i);
        ai::UnicodeString name;
        if (swatch && s_.swatchList->GetSwatchName(swatch, name) == kNoErr && Utf8(name) == wanted) found = swatch;
    }
    if (!found) throw ipt::MethodError("unknown", "No swatch named " + wanted, "name");
    ASErr error = kNoErr;
    ctx_->Edits().Run("PowerToys: S4 remove swatch", [&] { error = s_.swatchList->RemoveSwatch(list, found, deleteCustom); });
    Write("S4", Json{ { "event", "removeSwatch" }, { "name", wanted }, { "deleteCustomColor", deleteCustom }, { "error", error } });
    return Json{ { "removed", error == kNoErr }, { "error", error } };
}

Json SpikeProbes::S4MakePattern(const std::string& name) {
    if (!s_.pattern || !s_.matching || !s_.swatchList) throw ipt::MethodError("unavailable", "A suite for patterns was not acquired.");
    AIArtHandle** matches = nullptr;
    ai::int32 count = 0;
    if (s_.matching->GetSelectedArt(&matches, &count) != kNoErr || count < 1 || !matches) {
        throw ipt::MethodError("unavailable", "Select the art for the pattern first.");
    }
    AIArtHandle art = (*matches)[0];
    if (s_.memory) s_.memory->MdMemoryDisposeHandle(reinterpret_cast<AIMdMemoryHandle>(matches));
    // SetPatternArt takes a group whose backmost object is an unfilled,
    // unstroked bounding rectangle; anything else leaves a broken pattern.
    short type = kUnknownArt;
    if (s_.art) s_.art->GetArtType(art, &type);
    if (type != kGroupArt) throw ipt::MethodError("invalid", "Select a group whose backmost object is an unpainted bounding rectangle.");
    AIErr error = kNoErr;
    ctx_->Edits().Run("PowerToys: S4 make pattern", [&] {
        AIPatternHandle pattern = nullptr;
        error = s_.pattern->NewPattern(&pattern);
        if (!error) error = s_.pattern->SetPatternName(pattern, Unicode(name));
        if (!error) error = s_.pattern->SetPatternArt(pattern, art);
        if (error && pattern) {
            s_.pattern->DeletePattern(pattern);
            return;
        }
        AISwatchListRef list = nullptr;
        if (!error) error = s_.swatchList->GetSwatchList(nullptr, &list);
        if (!error && list) {
            AISwatchRef swatch = s_.swatchList->InsertNthSwatch(list, -1);
            AIColor color{};
            color.kind = kPattern;
            color.c.p.pattern = pattern;
            color.c.p.scale = AIRealPoint{ 1, 1 };
            if (swatch) {
                s_.swatchList->SetAIColor(swatch, &color);
                s_.swatchList->SetSwatchName(swatch, Unicode(name));
            }
        }
    });
    return Json{ { "made", error == kNoErr }, { "error", error } };
}

// =============================================================================
// S5: a copy of the document, written without touching it

std::string SpikeProbes::S5CopyPath() {
    const std::string folder =
        ctx_->Platform().FolderPath(ipt::Folder::Documents) + kSep + "Illustrator PowerToys" + kSep + "Spikes";
    ctx_->Platform().CreateFolder(folder);
    return folder + kSep + "copy-" + LocalTime("%Y%m%d-%H%M%S") + ".ai";
}

Json SpikeProbes::S5WriteCopy(const std::string& path, const std::string& how) {
    if (!s_.document || !ctx_->Docs().HasActive()) throw ipt::MethodError("unavailable", "No document is open.");
    const std::string name = ctx_->Docs().ActiveName();
    const bool modifiedBefore = Modified();
    const double start = SteadyMs();
    AIErr error = kNoErr;
    const ai::FilePath file(Unicode(path));
    if (how == "write") {
        error = s_.document->WriteDocument(file, kAINativeFileFormat, false);
    } else if (how == "saveCopy" || how == "batch") {
        ai::int32 options = kFileFormatWrite | kFileFormatSaveCopyOption | kFileFormatSuppressUI;
        if (how == "batch") options |= kFileFormatBatchExport;
        error = s_.document->WriteDocumentWithOptions(file, kAINativeFileFormat, options, nullptr, false, nullptr);
    } else {
        throw ipt::MethodError("invalid", "how must be write, saveCopy or batch", "how");
    }
    const double ms = SteadyMs() - start;
    Json out{ { "path", path }, { "how", how }, { "error", error }, { "ms", ms }, { "document", name },
              { "documentAfter", ctx_->Docs().ActiveName() }, { "modifiedBefore", modifiedBefore },
              { "modifiedAfter", Modified() } };
    Write("S5", Json{ { "event", "writeCopy" }, { "result", out } });
    return out;
}

// =============================================================================
// S6: edits from notifiers, undo kinds, the marker kept last

AILayerHandle SpikeProbes::FindMarker() {
    AILayerHandle layer = nullptr;
    if (!s_.layer || !ctx_->Docs().HasActive()) return nullptr;
    if (s_.layer->GetLayerByTitle(&layer, Unicode(kMarkerTitle)) != kNoErr) return nullptr;
    return layer;
}

AILayerHandle SpikeProbes::InsertMarker() {
    AILayerHandle layer = nullptr;
    if (s_.layer->InsertLayer(nullptr, kPlaceBelowAll, &layer) != kNoErr || !layer) return nullptr;
    s_.layer->SetLayerTitle(layer, Unicode(kMarkerTitle));
    return layer;
}

void SpikeProbes::SetUndoKind(const std::string& mode) {
    if (!s_.undo) return;
    if (mode == "silent") s_.undo->SetKind(kAISilentUndoContext);
    else if (mode == "append") s_.undo->SetKind(kAIAppendUndoContext);
    else s_.undo->SetKind(kAIStandardUndoContext);
}

void SpikeProbes::S6OnWrite(bool pre, const ipt::Notice& notice) {
    Json record{ { "event", pre ? "writePre" : "writePost" }, { "sittingStep", step_[2] + 1 }, { "mode", markerMode_ }, { "modifiedBefore", Modified() },
                 { "markerBefore", FindMarker() != nullptr }, { "selfInflicted", notice.selfInflicted } };
    if (markerMode_ == "insertInPre") {
        // Straight in the callback, silent: the question is whether it lands in the file.
        SetUndoKind("silent");
        if (pre && !FindMarker()) InsertMarker();
        if (!pre) {
            if (AILayerHandle m = FindMarker()) s_.layer->DeleteLayer(m);
        }
    } else if (markerMode_ == "stripInPre") {
        SetUndoKind("silent");
        if (pre) {
            if (AILayerHandle m = FindMarker()) {
                s_.layer->DeleteLayer(m);
                markerStripped_ = true;
            }
        } else if (markerStripped_) {
            InsertMarker();
            markerStripped_ = false;
        }
    }
    record["modifiedAfter"] = Modified();
    record["markerAfter"] = FindMarker() != nullptr;
    Write("S6", std::move(record));
}

void SpikeProbes::S6OnLayerChange(const ipt::Notice& notice) {
    if (!keepLast_ || notice.selfInflicted) return;
    ++s6Triggers_;
    ctx_->Tasks().Debounce("keep-last", 100, [this] { S6KeepLast(); });
}

void SpikeProbes::S6KeepLast() {
    if (!ctx_->Docs().HasActive()) return;
    ctx_->Edits().Run("PowerToys: S6 keep marker last", [this] {
        SetUndoKind(keepMode_);
        ++s6Edits_;
        ai::int32 count = 0;
        s_.layer->CountLayers(&count);
        AILayerHandle last = nullptr;
        if (count > 0) s_.layer->GetNthLayer(count - 1, &last);
        AILayerHandle marker = FindMarker();
        if (marker && marker == last) return;
        if (marker && keepHow_ == "move") {
            AIArtHandle markerGroup = nullptr;
            AIArtHandle lastGroup = nullptr;
            AIErr error = s_.art->GetFirstArtOfLayer(marker, &markerGroup);
            if (!error) error = s_.art->GetFirstArtOfLayer(last, &lastGroup);
            if (!error) error = s_.art->ReorderArt(markerGroup, kPlaceBelow, lastGroup);
            if (error) ++s6MoveErrors_;
            else ++s6Moves_;
            return;
        }
        if (marker) s_.layer->DeleteLayer(marker); // an empty layer: delete and re-insert
        InsertMarker();
        ++s6Moves_;
    });
}

Json SpikeProbes::S6Edit(const Json& params) {
    const std::string mode = params.at("mode").get<std::string>();
    const std::string title = params.at("title").get<std::string>();
    const bool deferred = params.at("deferred").get<bool>();
    auto edit = [this, mode, title] {
        SetUndoKind(mode);
        AILayerHandle layer = nullptr;
        if (s_.layer->InsertLayer(nullptr, kPlaceAboveAll, &layer) == kNoErr && layer) s_.layer->SetLayerTitle(layer, Unicode(title));
        Write("S6", Json{ { "event", "edit" }, { "mode", mode }, { "title", title } });
    };
    if (deferred) ctx_->Edits().Defer("PowerToys: S6 " + mode, edit);
    else ctx_->Edits().Run("PowerToys: S6 " + mode, edit);
    return Json{ { "mode", mode }, { "deferred", deferred } };
}

Json SpikeProbes::S6Stats() {
    ai::int32 count = 0;
    AILayerHandle last = nullptr;
    if (s_.layer && ctx_->Docs().HasActive()) {
        s_.layer->CountLayers(&count);
        if (count > 0) s_.layer->GetNthLayer(count - 1, &last);
    }
    AILayerHandle marker = FindMarker();
    return Json{ { "triggers", s6Triggers_ }, { "edits", s6Edits_ }, { "moves", s6Moves_ },
                 { "moveErrors", s6MoveErrors_ }, { "how", keepHow_ }, { "layers", count },
                 { "markerPresent", marker != nullptr }, { "markerIsLast", marker && marker == last } };
}

} // namespace

IPT_REGISTER_MODULE(SpikeProbes, "spike-probes")
