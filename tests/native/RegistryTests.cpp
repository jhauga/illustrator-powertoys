#include <catch2/catch_test_macros.hpp>

#include "lib/Notifiers.h"
#include "lib/Registry.h"
#include "lib/Safety.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace ipt;
using namespace std::chrono_literals;

namespace {

// Records every lifecycle call, and throws where told to.
class RecordingModule : public IModule {
public:
    explicit RecordingModule(std::vector<std::string>& calls, std::string id) : calls_(calls), id_(std::move(id)) {}
    void Register(ModuleContext&) override { Note("Register"); if (throwInRegister) throw std::runtime_error("no"); }
    void Enable(ModuleContext&) override { Note("Enable"); if (throwInEnable) throw std::runtime_error("enable failed"); }
    void Disable(ModuleContext&) override { Note("Disable"); }
    void Shutdown(ModuleContext&) override { Note("Shutdown"); }
    bool throwInRegister = false;
    bool throwInEnable = false;

private:
    void Note(const char* what) { calls_.push_back(id_ + "." + what); }
    std::vector<std::string>& calls_;
    std::string id_;
};

struct Fixture {
    std::vector<std::string> calls;
    std::vector<std::string> cleaned;
    std::vector<std::pair<std::string, ModuleState>> changes;
    TimePoint now = TimePoint() + 1000s;
    Registry registry;
    std::map<std::string, ModuleInfo> infos;
    std::map<std::string, std::unique_ptr<ModuleContext>> contexts;
    std::map<std::string, RecordingModule*> modules;

    Fixture() {
        Registry::Hooks hooks;
        hooks.now = [this] { return now; };
        hooks.cleanup = [this](const std::string& id) { cleaned.push_back(id); };
        hooks.stateChanged = [this](const std::string& id, ModuleState s) { changes.push_back({ id, s }); };
        registry.SetHooks(hooks);
    }

    RecordingModule& Add(const std::string& id, bool unofficial = false, std::vector<std::string> tested = { "30.x" }) {
        ModuleInfo info;
        info.id = id;
        info.name = id;
        info.unofficial = unofficial;
        info.testedHosts = std::move(tested);
        auto module = std::make_unique<RecordingModule>(calls, id);
        RecordingModule* raw = module.get();
        REQUIRE(registry.Add(info, SettingsSchema(), std::move(module)));
        infos[id] = info;
        ModuleContext::Services services;
        services.info = &registry.Find(id)->info;
        contexts[id] = std::make_unique<ModuleContext>(services);
        registry.AttachContext(id, contexts[id].get());
        modules[id] = raw;
        return *raw;
    }
};

GateContext Gate(bool safeMode = false) {
    GateContext gate;
    gate.safeMode = safeMode;
    gate.host = HostVersion::Parse("30.8.2");
    return gate;
}

} // namespace

TEST_CASE("Register runs on every module before any Enable", "[registry]") {
    Fixture f;
    f.Add("b-module");
    f.Add("a-module");
    f.registry.RegisterAll();
    f.registry.Enable("a-module", Gate());
    f.registry.Enable("b-module", Gate());
    CHECK(f.calls == std::vector<std::string>{ "a-module.Register", "b-module.Register", "a-module.Enable", "b-module.Enable" });
    f.registry.Disable("a-module");
    f.registry.ShutdownAll();
    CHECK(f.calls.back() == "b-module.Shutdown");
    CHECK(std::count(f.calls.begin(), f.calls.end(), "a-module.Shutdown") == 1);
    CHECK(f.cleaned == std::vector<std::string>{ "a-module" });
}

TEST_CASE("a module that throws three times in 60 seconds is suspended", "[registry]") {
    Fixture f;
    f.Add("swatch-guard");
    f.registry.RegisterAll();
    REQUIRE(f.registry.Enable("swatch-guard", Gate()).ok);
    const auto boom = [] { throw std::runtime_error("bad swatch"); };

    CHECK_FALSE(f.registry.Invoke("swatch-guard", "notifier", boom));
    f.now += 20s;
    CHECK_FALSE(f.registry.Invoke("swatch-guard", "notifier", boom));
    CHECK(f.registry.IsActive("swatch-guard")); // two failures: still on
    f.now += 20s;
    CHECK_FALSE(f.registry.Invoke("swatch-guard", "notifier", boom));
    CHECK_FALSE(f.registry.IsActive("swatch-guard"));
    const auto* record = f.registry.Find("swatch-guard");
    CHECK(record->state == ModuleState::Suspended);
    CHECK(record->statusLevel == StatusLevel::Error);
    CHECK(record->statusMessage.find("bad swatch") != std::string::npos);
    CHECK(f.calls.back() == "swatch-guard.Disable");
    CHECK(f.cleaned == std::vector<std::string>{ "swatch-guard" });

    // Suspended modules receive nothing more.
    bool ran = false;
    CHECK_FALSE(f.registry.Invoke("swatch-guard", "notifier", [&] { ran = true; }));
    CHECK_FALSE(ran);

    // "Try again" clears the suspension.
    f.registry.ResetBudget("swatch-guard");
    CHECK(f.registry.Enable("swatch-guard", Gate()).ok);
}

TEST_CASE("failures spread over more than 60 seconds do not suspend", "[registry]") {
    Fixture f;
    f.Add("color-copy");
    f.registry.RegisterAll();
    f.registry.Enable("color-copy", Gate());
    for (int i = 0; i < 5; ++i) {
        f.registry.Invoke("color-copy", "menu", [] { throw std::runtime_error("x"); });
        f.now += 31s;
    }
    CHECK(f.registry.IsActive("color-copy"));

    FailureBudget budget;
    const TimePoint t = TimePoint() + 100s;
    CHECK_FALSE(budget.Record(t));
    CHECK_FALSE(budget.Record(t + 59s));
    CHECK(budget.Record(t + 59s));
    CHECK(budget.Recent(t + 59s) == 3);
}

TEST_CASE("each subscriber gets the notice made right for it", "[registry]") {
    NotifierRouter router;
    std::vector<std::pair<std::string, bool>> received;
    for (const char* owner : { "custom-layers-panel", "layers-bottom-cue" }) {
        router.Subscribe(notifiers::LayerListChanged, owner, [&received, owner](const Notice& n) { received.push_back({ owner, n.selfInflicted }); });
    }
    Notice notice;
    notice.name = notifiers::LayerListChanged;
    // The panel's own edit: an echo for the panel, a change for Bottom Cue.
    const auto personalize = [](const std::string& owner, Notice& n) { n.selfInflicted = owner == "custom-layers-panel"; };
    CHECK(router.Dispatch(notice, {}, {}, personalize) == 2);
    CHECK(received == std::vector<std::pair<std::string, bool>>{ { "custom-layers-panel", true }, { "layers-bottom-cue", false } });
    CHECK_FALSE(notice.selfInflicted); // the one passed in is left as it was
}

TEST_CASE("disabled modules receive nothing", "[registry]") {
    Fixture f;
    f.Add("bottom-cue");
    f.Add("snapshot-saver");
    f.registry.RegisterAll();
    f.registry.Enable("bottom-cue", Gate());

    NotifierRouter router;
    std::vector<std::string> received;
    router.Subscribe(notifiers::LayerSet, "bottom-cue", [&](const Notice&) { received.push_back("bottom-cue"); });
    router.Subscribe(notifiers::LayerSet, "snapshot-saver", [&](const Notice&) { received.push_back("snapshot-saver"); });
    const auto isActive = [&](const std::string& id) { return f.registry.IsActive(id); };
    const auto invoke = [&](const std::string& id, const std::function<void()>& call) { f.registry.Invoke(id, "notifier", call); };

    Notice notice;
    notice.name = notifiers::LayerSet;
    CHECK(router.Dispatch(notice, isActive, invoke) == 1);
    CHECK(received == std::vector<std::string>{ "bottom-cue" });
    CHECK(router.Wanted(notifiers::LayerSet, isActive));

    f.registry.Disable("bottom-cue");
    CHECK(router.Dispatch(notice, isActive, invoke) == 0);
    CHECK_FALSE(router.Wanted(notifiers::LayerSet, isActive));
    CHECK(received.size() == 1);

    bool ran = false;
    CHECK_FALSE(f.registry.Invoke("snapshot-saver", "task", [&] { ran = true; }));
    CHECK_FALSE(ran);
}

TEST_CASE("safe mode and the host gate keep modules off", "[registry]") {
    Fixture f;
    f.Add("color-copy");
    f.Add("scroll-boost", true, { "30.x" });
    f.registry.RegisterAll();

    const auto safe = f.registry.Enable("color-copy", Gate(true));
    CHECK_FALSE(safe.ok);
    CHECK(safe.state == ModuleState::SafeMode);
    CHECK(std::find(f.calls.begin(), f.calls.end(), "color-copy.Enable") == f.calls.end());

    GateContext newer = Gate();
    newer.host = HostVersion::Parse("31.0.0");
    const auto gated = f.registry.Enable("scroll-boost", newer);
    CHECK(gated.state == ModuleState::Gated);
    newer.hostConfirmed = [](const std::string& id) { return id == "scroll-boost"; };
    CHECK(f.registry.Enable("scroll-boost", newer).ok);
    f.registry.Disable("scroll-boost");
    GateContext allowed = Gate();
    allowed.host = HostVersion::Parse("31.0.0");
    allowed.allowUntestedHosts = true;
    CHECK(f.registry.Enable("scroll-boost", allowed).ok);

    // Official modules ignore the gate.
    GateContext untested = Gate();
    untested.host = HostVersion::Parse("31.0.0");
    CHECK(f.registry.Enable("color-copy", untested).ok);
}

TEST_CASE("a module whose Register throws never starts", "[registry]") {
    Fixture f;
    f.Add("broken").throwInRegister = true;
    f.Add("fine");
    f.registry.RegisterAll();
    CHECK(f.registry.Find("broken")->state == ModuleState::Failed);
    CHECK_FALSE(f.registry.Enable("broken", Gate()).ok);
    CHECK(f.registry.Enable("fine", Gate()).ok);
}

TEST_CASE("an Enable that throws is undone", "[registry]") {
    Fixture f;
    f.Add("half").throwInEnable = true;
    f.registry.RegisterAll();
    const auto result = f.registry.Enable("half", Gate());
    CHECK_FALSE(result.ok);
    CHECK(result.reason == "enable failed");
    CHECK(f.calls.back() == "half.Disable");
    CHECK(f.registry.Find("half")->state == ModuleState::Off);
    CHECK(f.registry.Find("half")->statusLevel == StatusLevel::Error);
}

TEST_CASE("manifests are parsed and checked", "[registry]") {
    const auto ok = ParseManifest(Json::parse(R"({
      "id": "scroll-boost", "name": "Scroll Boost", "summary": "Faster scrolling.", "stability": "stable",
      "unofficial": true, "defaultEnabled": false, "settingsVersion": 2, "testedHosts": ["30.x"], "docs": "scroll-boost",
      "settings": [ { "key": "multiplier", "type": "number", "min": 1, "max": 5, "default": 2 } ],
      "ui": { "extensions": [] } })"));
    CHECK(ok.errors.empty());
    CHECK(ok.info.unofficial);
    CHECK(ok.info.settingsVersion == 2);
    CHECK(ok.schema.Find("multiplier"));

    CHECK_FALSE(ParseManifest(Json::parse(R"({"name":"No Id"})")).errors.empty());
    CHECK_FALSE(ParseManifest(Json::parse(R"({"id":"Not_Kebab","name":"x"})")).errors.empty());
    CHECK_FALSE(ParseManifest(Json::parse(R"({"id":"core","name":"x"})")).errors.empty());
    CHECK_FALSE(ParseManifest(Json::parse(R"({"id":"a","name":"x","testedHosts":["thirty"]})")).errors.empty());
    CHECK_FALSE(ParseManifest(Json::parse(R"({"id":"a","name":"x","settingsVersion":0})")).errors.empty());

    // A settings page of the module's own: a plain relative path to a .js file.
    const auto page = ParseManifest(Json::parse(R"({"id":"a","name":"x","ui":{"settingsPage":"swatch-guard/settings-page.js"}})"));
    CHECK(page.errors.empty());
    CHECK(page.info.ui["settingsPage"] == "swatch-guard/settings-page.js");
    for (const char* bad : { "../evil.js", "/abs/page.js", "a\\\\b.js", "page.mjs", "Page.js", "a//b.js", "https://x/y.js" }) {
        const auto parsed = ParseManifest(Json{ { "id", "a" }, { "name", "x" }, { "ui", { { "settingsPage", bad } } } });
        INFO(bad);
        CHECK_FALSE(parsed.errors.empty());
        CHECK_FALSE(parsed.info.ui.contains("settingsPage"));
    }
}

TEST_CASE("safe mode is decided from the sentinel, the file and the environment", "[registry]") {
    CHECK(DecideSafeMode(false, false, false) == SafeModeReason::None);
    CHECK(DecideSafeMode(true, false, false) == SafeModeReason::Crash);
    CHECK(DecideSafeMode(true, true, false) == SafeModeReason::File);
    CHECK(DecideSafeMode(false, false, true) == SafeModeReason::Environment);
    CHECK(std::string(ToString(SafeModeReason::Crash)) == "crash");
}

// --- Static registration ----------------------------------------------------

namespace {
class FirstStatic : public RecordingModule {
public:
    FirstStatic() : RecordingModule(sink, "first") {}
    static inline std::vector<std::string> sink;
};
class SecondStatic : public RecordingModule {
public:
    SecondStatic() : RecordingModule(sink, "second") {}
    static inline std::vector<std::string> sink;
};
} // namespace

IPT_REGISTER_MODULE(FirstStatic, "test-first")
IPT_REGISTER_MODULE(SecondStatic, "test-second")

TEST_CASE("static registration finds every module compiled in", "[registry]") {
    const auto& all = detail::RegisteredModules();
    const auto find = [&](const std::string& id) {
        return std::find_if(all.begin(), all.end(), [&](const auto& m) { return m.id == id; }) != all.end();
    };
    CHECK(find("test-first"));
    CHECK(find("test-second"));
    for (const auto& m : all) CHECK(m.factory() != nullptr);
}
