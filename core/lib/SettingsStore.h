// settings.json: per-user, validated against each schema, written whole and
// atomically, with unreadable files set aside and unknown keys kept.
#pragma once

#include <ipt/Json.h>
#include <ipt/SettingsSchema.h>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

struct ModuleSettingsSpec {
    std::string id;
    SettingsSchema schema;
    int settingsVersion = 1;
    bool defaultEnabled = false;
    // IModule::MigrateSettings; may throw.
    std::function<Json(int fromVersion, Json old)> migrate;
};

struct PatchResult {
    bool ok = false;
    std::vector<SettingsError> errors;
    Json before; // effective values before and after
    Json after;
    std::vector<std::string> changed;
};

class SettingsStore {
public:
    explicit SettingsStore(std::string path);

    void SetCoreSchema(SettingsSchema schema);
    void AddModule(ModuleSettingsSpec spec);

    struct LoadReport {
        enum class Outcome { Loaded, Missing, Recovered };
        Outcome outcome = Outcome::Missing;
        std::string backupPath;         // where an unreadable file went
        std::vector<std::string> notes; // values put back to defaults, upgrades
        bool needsSave = false;         // the file should be written now
    };
    // backupSuffix names a set-aside file: settings.json.bad-<suffix>.
    LoadReport Load(std::string_view backupSuffix);
    bool Save(std::string* error = nullptr);
    // True when another process (another Illustrator) wrote the file.
    bool ChangedOnDisk() const;

    const Json& Core() const { return core_; }
    PatchResult PatchCore(const Json& patch);

    bool HasModule(std::string_view id) const;
    bool Enabled(std::string_view id) const;
    void SetEnabled(std::string_view id, bool enabled);
    const Json& Values(std::string_view id) const;
    PatchResult Patch(std::string_view id, const Json& patch);
    Json Reset(std::string_view id);
    // "core" for the core's own schema.
    const SettingsSchema* Schema(std::string_view id) const;

    // The file's content, as Save writes it.
    Json Document() const;
    const std::string& Path() const { return path_; }

private:
    struct Entry {
        ModuleSettingsSpec spec;
        Json values = Json::object();
        bool enabled = false;
        int storedVersion = 1;
        bool foreign = false; // written by a newer build: kept as is unless changed here
        bool dirty = false;
        Json raw;             // the entry as read
    };

    void ApplyStored(Entry& entry, const Json& stored, LoadReport& report);
    static PatchResult ApplyPatch(const SettingsSchema& schema, Json& values, const Json& patch);

    std::string path_;
    SettingsSchema coreSchema_;
    Json core_ = Json::object();
    std::map<std::string, Entry, std::less<>> modules_;
    Json raw_ = Json::object();
    std::optional<std::int64_t> stamp_;
};

// state.json: small per-module data that is not a setting.
class StateStore {
public:
    explicit StateStore(std::string path);
    // An unreadable file is set aside as state.json.bad-<suffix>.
    bool Load(std::string_view backupSuffix);
    bool Save(std::string* error = nullptr);
    bool Dirty() const { return dirty_; }

    Json Get(std::string_view module, std::string_view key) const;
    void Set(std::string_view module, std::string_view key, Json value);
    void Erase(std::string_view module, std::string_view key);

private:
    std::string path_;
    Json doc_;
    bool dirty_ = false;
};

} // namespace ipt
