#include <catch2/catch_test_macros.hpp>

#include "lib/Files.h"
#include "lib/SettingsStore.h"

#include "TempDir.h"

#include <stdexcept>

using namespace ipt;

namespace {

SettingsSchema Schema(const char* text) {
    std::vector<SettingsError> errors;
    SettingsSchema schema = SettingsSchema::Parse(Json::parse(text), &errors);
    REQUIRE(errors.empty());
    return schema;
}

SettingsSchema CoreSchema() {
    return Schema(R"([
      { "key": "logLevel", "type": "enum", "options": [ { "value": "error" }, { "value": "info" } ], "default": "info" },
      { "key": "showWelcome", "type": "boolean", "default": true } ])");
}

ModuleSettingsSpec ScrollSpec(int version = 1) {
    ModuleSettingsSpec spec;
    spec.id = "scroll-boost";
    spec.settingsVersion = version;
    spec.defaultEnabled = false;
    spec.schema = Schema(R"([
      { "key": "multiplier", "type": "number", "min": 1, "max": 5, "default": 2 },
      { "key": "activation", "type": "enum", "options": [ { "value": "modifier" }, { "value": "acceleration" } ],
        "default": "modifier" } ])");
    return spec;
}

SettingsStore MakeStore(const std::string& path, int version = 1) {
    SettingsStore store(path);
    store.SetCoreSchema(CoreSchema());
    store.AddModule(ScrollSpec(version));
    return store;
}

Json ReadJson(const std::string& path) {
    const auto text = files::Read(path);
    REQUIRE(text.has_value());
    return Json::parse(*text);
}

} // namespace

TEST_CASE("a missing file gives defaults and asks to be written", "[settings]") {
    TempDir dir;
    SettingsStore store = MakeStore(dir.File("settings.json"));
    const auto report = store.Load("20261128-0000");
    CHECK(report.outcome == SettingsStore::LoadReport::Outcome::Missing);
    CHECK(report.needsSave);
    CHECK(store.Values("scroll-boost")["multiplier"] == 2);
    CHECK_FALSE(store.Enabled("scroll-boost"));

    REQUIRE(store.Save());
    const Json doc = ReadJson(dir.File("settings.json"));
    CHECK(doc["fileVersion"] == 1);
    CHECK(doc["core"]["logLevel"] == "info");
    CHECK(doc["modules"]["scroll-boost"]["enabled"] == false);
    CHECK(doc["modules"]["scroll-boost"]["settingsVersion"] == 1);
    CHECK(doc["modules"]["scroll-boost"]["settings"]["multiplier"] == 2); // written whole, defaults included
}

TEST_CASE("patches are validated and errors come back by path", "[settings]") {
    TempDir dir;
    SettingsStore store = MakeStore(dir.File("settings.json"));
    store.Load("x");
    const PatchResult bad = store.Patch("scroll-boost", Json{ { "multiplier", 9 } });
    CHECK_FALSE(bad.ok);
    REQUIRE(bad.errors.size() == 1);
    CHECK(bad.errors[0].path == "multiplier");
    CHECK(store.Values("scroll-boost")["multiplier"] == 2); // nothing applied

    const PatchResult good = store.Patch("scroll-boost", Json{ { "multiplier", 3 }, { "activation", "modifier" } });
    CHECK(good.ok);
    CHECK(good.changed == std::vector<std::string>{ "multiplier" });
    CHECK(good.before["multiplier"] == 2);
    CHECK(good.after["multiplier"] == 3);

    CHECK_FALSE(store.Patch("no-such-module", Json{ { "a", 1 } }).ok);
    CHECK(store.PatchCore(Json{ { "logLevel", "error" } }).ok);
    CHECK_FALSE(store.PatchCore(Json{ { "logLevel", "loud" } }).ok);
}

TEST_CASE("values survive a save and a reload", "[settings]") {
    TempDir dir;
    {
        SettingsStore store = MakeStore(dir.File("settings.json"));
        store.Load("x");
        store.SetEnabled("scroll-boost", true);
        store.Patch("scroll-boost", Json{ { "multiplier", 4 } });
        REQUIRE(store.Save());
    }
    SettingsStore again = MakeStore(dir.File("settings.json"));
    const auto report = again.Load("x");
    CHECK(report.outcome == SettingsStore::LoadReport::Outcome::Loaded);
    CHECK_FALSE(report.needsSave);
    CHECK(again.Enabled("scroll-boost"));
    CHECK(again.Values("scroll-boost")["multiplier"] == 4);
}

TEST_CASE("unknown keys, modules and fields are kept", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path, R"({
      "fileVersion": 1, "fromNewerBuild": {"x": 1},
      "core": { "logLevel": "info", "futureCoreKey": true },
      "modules": {
        "scroll-boost": { "enabled": true, "settingsVersion": 1, "settings": { "multiplier": 3, "futureKey": "kept" } },
        "uninstalled-module": { "enabled": true, "settings": { "a": 1 } }
      } })"));
    SettingsStore store = MakeStore(path);
    store.Load("x");
    store.Patch("scroll-boost", Json{ { "multiplier", 4 } });
    REQUIRE(store.Save());
    const Json doc = ReadJson(path);
    CHECK(doc["fromNewerBuild"]["x"] == 1);
    CHECK(doc["core"]["futureCoreKey"] == true);
    CHECK(doc["modules"]["scroll-boost"]["settings"]["futureKey"] == "kept");
    CHECK(doc["modules"]["scroll-boost"]["settings"]["multiplier"] == 4);
    CHECK(doc["modules"]["uninstalled-module"]["settings"]["a"] == 1);
}

TEST_CASE("an invalid stored value falls back to its default", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path,
        R"({"fileVersion":1,"modules":{"scroll-boost":{"enabled":true,"settingsVersion":1,"settings":{"multiplier":99}}}})"));
    SettingsStore store = MakeStore(path);
    const auto report = store.Load("x");
    CHECK(store.Values("scroll-boost")["multiplier"] == 2);
    CHECK(report.needsSave);
    CHECK_FALSE(report.notes.empty());
}

TEST_CASE("a corrupt file is set aside and defaults are used", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path, "{ this is not json"));
    SettingsStore store = MakeStore(path);
    const auto report = store.Load("20261128-101500");
    CHECK(report.outcome == SettingsStore::LoadReport::Outcome::Recovered);
    CHECK(report.backupPath == path + ".bad-20261128-101500");
    CHECK(files::Read(report.backupPath) == std::optional<std::string>("{ this is not json"));
    CHECK_FALSE(files::Exists(path));
    CHECK(report.needsSave);
    CHECK(store.Values("scroll-boost")["multiplier"] == 2);
}

TEST_CASE("the write is atomic: no temporary file is left behind", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    SettingsStore store = MakeStore(path);
    store.Load("x");
    REQUIRE(store.Save());
    REQUIRE(store.Save()); // replacing an existing file
    CHECK(files::Exists(path));
    CHECK_FALSE(files::Exists(path + ".tmp"));
    CHECK(files::List(dir.Path()).size() == 1);
}

TEST_CASE("module settings migrate from each older version", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path,
        R"({"fileVersion":1,"modules":{"scroll-boost":{"enabled":true,"settingsVersion":1,"settings":{"speed":3}}}})"));

    SettingsStore store(path);
    store.SetCoreSchema(CoreSchema());
    ModuleSettingsSpec spec = ScrollSpec(3);
    std::vector<int> calls;
    // Version 2 renamed speed to multiplier; version 3 added activation.
    spec.migrate = [&](int from, Json old) {
        calls.push_back(from);
        if (from < 2 && old.contains("speed")) {
            old["multiplier"] = old["speed"];
            old.erase("speed");
        }
        if (from < 3) old["activation"] = "acceleration";
        return old;
    };
    store.AddModule(spec);
    const auto report = store.Load("x");
    CHECK(calls == std::vector<int>{ 1 });
    CHECK(report.needsSave);
    CHECK(store.Values("scroll-boost")["multiplier"] == 3);
    CHECK(store.Values("scroll-boost")["activation"] == "acceleration");
    REQUIRE(store.Save());
    CHECK(ReadJson(path)["modules"]["scroll-boost"]["settingsVersion"] == 3);

    // From version 2, the same function runs only the later step.
    REQUIRE(files::WriteAtomic(path,
        R"({"fileVersion":1,"modules":{"scroll-boost":{"enabled":true,"settingsVersion":2,"settings":{"multiplier":4}}}})"));
    calls.clear();
    store.Load("x");
    CHECK(calls == std::vector<int>{ 2 });
    CHECK(store.Values("scroll-boost")["multiplier"] == 4);
    CHECK(store.Values("scroll-boost")["activation"] == "acceleration");
}

TEST_CASE("a migration that throws leaves defaults, not a crash", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path,
        R"({"modules":{"scroll-boost":{"settingsVersion":1,"settings":{"multiplier":4}}}})"));
    SettingsStore store(path);
    store.SetCoreSchema(CoreSchema());
    ModuleSettingsSpec spec = ScrollSpec(2);
    spec.migrate = [](int, Json) -> Json { throw std::runtime_error("broken"); };
    store.AddModule(spec);
    const auto report = store.Load("x");
    CHECK(store.Values("scroll-boost")["multiplier"] == 2);
    CHECK_FALSE(report.notes.empty());
}

TEST_CASE("a file with no fileVersion is upgraded", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path, R"({"modules":{"scroll-boost":{"enabled":true,"settings":{"multiplier":3}}}})"));
    SettingsStore store = MakeStore(path);
    const auto report = store.Load("x");
    CHECK(report.needsSave);
    CHECK(store.Values("scroll-boost")["multiplier"] == 3);
    REQUIRE(store.Save());
    CHECK(ReadJson(path)["fileVersion"] == 1);
}

TEST_CASE("settings from a newer build are kept as they are", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    const char* newer =
        R"({"fileVersion":1,"modules":{"scroll-boost":{"enabled":true,"settingsVersion":5,"settings":{"multiplier":3,"curve":"ease"}}}})";
    REQUIRE(files::WriteAtomic(path, newer));
    SettingsStore store = MakeStore(path);
    store.Load("x");
    CHECK(store.Values("scroll-boost")["multiplier"] == 3);
    store.PatchCore(Json{ { "showWelcome", false } }); // a change somewhere else
    REQUIRE(store.Save());
    const Json entry = ReadJson(path)["modules"]["scroll-boost"];
    CHECK(entry["settingsVersion"] == 5);
    CHECK(entry["settings"]["curve"] == "ease");
}

TEST_CASE("reset keeps keys a newer build wrote", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    REQUIRE(files::WriteAtomic(path,
        R"({"fileVersion":1,"modules":{"scroll-boost":{"enabled":true,"settingsVersion":1,"settings":{"multiplier":4,"futureKey":1}}}})"));
    SettingsStore store = MakeStore(path);
    store.Load("x");
    const Json values = store.Reset("scroll-boost");
    CHECK(values["multiplier"] == 2);
    CHECK(values["futureKey"] == 1);
}

TEST_CASE("a write by another process is noticed", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("settings.json");
    SettingsStore store = MakeStore(path);
    store.Load("x");
    REQUIRE(store.Save());
    CHECK_FALSE(store.ChangedOnDisk());
    SettingsStore other = MakeStore(path);
    other.Load("x");
    other.SetEnabled("scroll-boost", true);
    // File times can be coarse; make sure the stamp moves.
    const auto before = files::ModifiedStamp(path);
    for (int i = 0; i < 200 && files::ModifiedStamp(path) == before; ++i) REQUIRE(other.Save());
    CHECK(store.ChangedOnDisk());
    store.Load("x");
    CHECK(store.Enabled("scroll-boost"));
}

TEST_CASE("state.json keeps one slice per module", "[settings]") {
    TempDir dir;
    const std::string path = dir.File("state.json");
    {
        StateStore state(path);
        CHECK(state.Load("x"));
        state.Set("command-palette", "recent", Json::array({ "New Layer" }));
        CHECK(state.Dirty());
        REQUIRE(state.Save());
        CHECK_FALSE(state.Dirty());
    }
    StateStore state(path);
    REQUIRE(state.Load("x"));
    CHECK(state.Get("command-palette", "recent") == Json::array({ "New Layer" }));
    CHECK(state.Get("command-palette", "missing").is_null());
    CHECK(state.Get("other", "recent").is_null());
    state.Erase("command-palette", "recent");
    CHECK(state.Get("command-palette", "recent").is_null());

    REQUIRE(files::WriteAtomic(path, "not json"));
    StateStore broken(path);
    CHECK_FALSE(broken.Load("y"));
    CHECK(files::Exists(path + ".bad-y"));
}
