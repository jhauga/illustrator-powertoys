#include "lib/SettingsStore.h"

#include "lib/Files.h"
#include "lib/Migrate.h"

#include <algorithm>
#include <exception>

namespace ipt {
namespace {

const Json& EmptyObject() {
    static const Json empty = Json::object();
    return empty;
}

std::optional<Json> ParseObject(const std::string& text) {
    std::string_view body(text);
    if (body.size() >= 3 && static_cast<unsigned char>(body[0]) == 0xEF &&
        static_cast<unsigned char>(body[1]) == 0xBB && static_cast<unsigned char>(body[2]) == 0xBF) {
        body.remove_prefix(3); // a UTF-8 byte order mark from a hand edit
    }
    Json parsed = Json::parse(body.begin(), body.end(), nullptr, false);
    if (parsed.is_discarded() || !parsed.is_object()) return std::nullopt;
    return parsed;
}

int IntOr(const Json& object, const char* key, int fallback) {
    if (!object.is_object()) return fallback;
    const auto it = object.find(key);
    return it != object.end() && it->is_number_integer() ? it->get<int>() : fallback;
}

void Note(std::vector<std::string>& notes, std::string_view where, const std::vector<SettingsError>& warnings) {
    for (const auto& w : warnings) {
        notes.push_back(std::string(where) + "." + w.path + ": " + w.message + "; the default is used");
    }
}

} // namespace

SettingsStore::SettingsStore(std::string path) : path_(std::move(path)) {}

void SettingsStore::SetCoreSchema(SettingsSchema schema) {
    coreSchema_ = std::move(schema);
    core_ = coreSchema_.Defaults();
}

void SettingsStore::AddModule(ModuleSettingsSpec spec) {
    Entry entry;
    entry.values = spec.schema.Defaults();
    entry.enabled = spec.defaultEnabled;
    entry.storedVersion = spec.settingsVersion;
    std::string id = spec.id;
    entry.spec = std::move(spec);
    modules_[std::move(id)] = std::move(entry);
}

void SettingsStore::ApplyStored(Entry& entry, const Json& stored, LoadReport& report) {
    entry.raw = stored;
    entry.dirty = false;
    entry.foreign = false;
    const ModuleSettingsSpec& spec = entry.spec;

    entry.enabled = spec.defaultEnabled;
    if (stored.is_object() && stored.contains("enabled") && stored["enabled"].is_boolean()) {
        entry.enabled = stored["enabled"].get<bool>();
    }

    Json settings = Json::object();
    if (stored.is_object() && stored.contains("settings") && stored["settings"].is_object()) settings = stored["settings"];
    const bool hasStored = stored.is_object();
    entry.storedVersion = std::max(1, IntOr(stored, "settingsVersion", hasStored ? 1 : spec.settingsVersion));

    if (hasStored && entry.storedVersion < spec.settingsVersion) {
        try {
            settings = spec.migrate ? spec.migrate(entry.storedVersion, settings) : settings;
            report.notes.push_back(spec.id + " settings upgraded from version " + std::to_string(entry.storedVersion) +
                                   " to " + std::to_string(spec.settingsVersion));
        } catch (const std::exception& e) {
            report.notes.push_back(spec.id + " settings could not be upgraded (" + e.what() + "); defaults are used");
            settings = Json::object();
        }
        entry.storedVersion = spec.settingsVersion;
        entry.dirty = true;
        report.needsSave = true;
    } else if (entry.storedVersion > spec.settingsVersion) {
        entry.foreign = true;
        report.notes.push_back(spec.id + " settings were written by a newer version (" +
                               std::to_string(entry.storedVersion) + "); they are read, and kept as they are");
    }

    std::vector<SettingsError> warnings;
    entry.values = spec.schema.Effective(settings, &warnings);
    if (!warnings.empty()) {
        Note(report.notes, spec.id, warnings);
        if (!entry.foreign) {
            entry.dirty = true;
            report.needsSave = true;
        }
    }
    if (!hasStored) report.needsSave = true;
}

SettingsStore::LoadReport SettingsStore::Load(std::string_view backupSuffix) {
    LoadReport report;
    raw_ = Json::object();
    stamp_.reset();

    const auto text = files::Read(path_);
    if (!text) {
        report.outcome = files::Exists(path_) ? LoadReport::Outcome::Recovered : LoadReport::Outcome::Missing;
        if (report.outcome == LoadReport::Outcome::Recovered) report.notes.push_back("settings.json could not be read");
    } else if (auto parsed = ParseObject(*text)) {
        report.outcome = LoadReport::Outcome::Loaded;
        raw_ = std::move(*parsed);
    } else {
        report.outcome = LoadReport::Outcome::Recovered;
        const std::string backup = path_ + ".bad-" + std::string(backupSuffix);
        if (files::Rename(path_, backup)) report.backupPath = backup;
        report.notes.push_back("settings.json was not valid JSON and was set aside; defaults are used");
    }
    if (report.outcome != LoadReport::Outcome::Loaded) report.needsSave = true;

    const int fileVersion = IntOr(raw_, "fileVersion", 0);
    if (report.outcome == LoadReport::Outcome::Loaded && fileVersion < kSettingsFileVersion) {
        raw_ = MigrateSettingsFile(std::move(raw_), fileVersion, &report.notes);
        report.needsSave = true;
    } else if (fileVersion > kSettingsFileVersion) {
        report.notes.push_back("settings.json has layout " + std::to_string(fileVersion) +
                               ", newer than this version; unknown parts are kept");
    }

    std::vector<SettingsError> warnings;
    core_ = coreSchema_.Effective(raw_.contains("core") ? raw_["core"] : Json::object(), &warnings);
    if (!warnings.empty()) {
        Note(report.notes, "core", warnings);
        report.needsSave = true;
    }

    const Json modules = raw_.contains("modules") && raw_["modules"].is_object() ? raw_["modules"] : Json::object();
    for (auto& [id, entry] : modules_) {
        const auto it = modules.find(id);
        ApplyStored(entry, it != modules.end() ? *it : Json(), report);
    }

    if (report.outcome == LoadReport::Outcome::Loaded) stamp_ = files::ModifiedStamp(path_);
    return report;
}

Json SettingsStore::Document() const {
    Json doc = raw_.is_object() ? raw_ : Json::object();
    doc["fileVersion"] = std::max(kSettingsFileVersion, IntOr(raw_, "fileVersion", kSettingsFileVersion));
    doc["core"] = core_;
    Json modules = doc.contains("modules") && doc["modules"].is_object() ? doc["modules"] : Json::object();
    for (const auto& [id, entry] : modules_) {
        if (entry.foreign && !entry.dirty && entry.raw.is_object()) {
            modules[id] = entry.raw;
            continue;
        }
        modules[id] = Json{ { "enabled", entry.enabled },
                            { "settingsVersion", entry.foreign ? entry.storedVersion : entry.spec.settingsVersion },
                            { "settings", entry.values } };
    }
    doc["modules"] = std::move(modules);
    return doc;
}

bool SettingsStore::Save(std::string* error) {
    const std::string folder = path_.substr(0, path_.find_last_of("\\/"));
    if (!folder.empty() && folder != path_) files::CreateDirectories(folder);
    const Json doc = Document();
    if (!files::WriteAtomic(path_, doc.dump(2) + "\n", error)) return false;
    raw_ = doc;
    for (auto& [id, entry] : modules_) {
        entry.raw = raw_["modules"][id];
        entry.dirty = false;
    }
    stamp_ = files::ModifiedStamp(path_);
    return true;
}

bool SettingsStore::ChangedOnDisk() const {
    const auto now = files::ModifiedStamp(path_);
    return now != stamp_;
}

PatchResult SettingsStore::ApplyPatch(const SettingsSchema& schema, Json& values, const Json& patch) {
    PatchResult result;
    result.errors = schema.ValidatePatch(patch);
    if (!result.errors.empty()) return result;
    result.before = values;
    for (const auto& [key, value] : patch.items()) {
        const auto checked = SettingsSchema::Check(*schema.Find(key), value);
        if (values[key] != *checked) result.changed.push_back(key);
        values[key] = *checked;
    }
    result.after = values;
    result.ok = true;
    return result;
}

PatchResult SettingsStore::PatchCore(const Json& patch) { return ApplyPatch(coreSchema_, core_, patch); }

bool SettingsStore::HasModule(std::string_view id) const { return modules_.find(id) != modules_.end(); }

bool SettingsStore::Enabled(std::string_view id) const {
    const auto it = modules_.find(id);
    return it != modules_.end() && it->second.enabled;
}

void SettingsStore::SetEnabled(std::string_view id, bool enabled) {
    const auto it = modules_.find(id);
    if (it == modules_.end()) return;
    it->second.enabled = enabled;
    it->second.dirty = true;
}

const Json& SettingsStore::Values(std::string_view id) const {
    const auto it = modules_.find(id);
    return it != modules_.end() ? it->second.values : EmptyObject();
}

PatchResult SettingsStore::Patch(std::string_view id, const Json& patch) {
    const auto it = modules_.find(id);
    if (it == modules_.end()) {
        PatchResult result;
        result.errors.push_back({ "", "unknown", "there is no module \"" + std::string(id) + "\"" });
        return result;
    }
    PatchResult result = ApplyPatch(it->second.spec.schema, it->second.values, patch);
    if (result.ok) it->second.dirty = true;
    return result;
}

Json SettingsStore::Reset(std::string_view id) {
    const auto it = modules_.find(id);
    if (it == modules_.end()) return Json::object();
    Entry& entry = it->second;
    Json values = entry.spec.schema.Defaults();
    for (const auto& [key, value] : entry.values.items()) {
        if (!entry.spec.schema.Find(key)) values[key] = value; // keep what a newer build wrote
    }
    entry.values = values;
    entry.dirty = true;
    return values;
}

const SettingsSchema* SettingsStore::Schema(std::string_view id) const {
    if (id == "core") return &coreSchema_;
    const auto it = modules_.find(id);
    return it != modules_.end() ? &it->second.spec.schema : nullptr;
}

// ---------------------------------------------------------------------------

StateStore::StateStore(std::string path)
    : path_(std::move(path)), doc_(Json{ { "fileVersion", 1 }, { "modules", Json::object() } }) {}

bool StateStore::Load(std::string_view backupSuffix) {
    dirty_ = false;
    doc_ = Json{ { "fileVersion", 1 }, { "modules", Json::object() } };
    const auto text = files::Read(path_);
    if (!text) return !files::Exists(path_);
    auto parsed = ParseObject(*text);
    if (!parsed) {
        files::Rename(path_, path_ + ".bad-" + std::string(backupSuffix));
        return false;
    }
    doc_ = std::move(*parsed);
    if (!doc_.contains("modules") || !doc_["modules"].is_object()) doc_["modules"] = Json::object();
    return true;
}

bool StateStore::Save(std::string* error) {
    const std::string folder = path_.substr(0, path_.find_last_of("\\/"));
    if (!folder.empty() && folder != path_) files::CreateDirectories(folder);
    if (!files::WriteAtomic(path_, doc_.dump(2) + "\n", error)) return false;
    dirty_ = false;
    return true;
}

Json StateStore::Get(std::string_view module, std::string_view key) const {
    const Json& modules = doc_["modules"];
    const auto m = modules.find(module);
    if (m == modules.end() || !m->is_object()) return nullptr;
    const auto k = m->find(key);
    return k != m->end() ? *k : Json();
}

void StateStore::Set(std::string_view module, std::string_view key, Json value) {
    Json& slice = doc_["modules"][std::string(module)];
    if (!slice.is_object()) slice = Json::object();
    if (slice.contains(key) && slice[std::string(key)] == value) return;
    slice[std::string(key)] = std::move(value);
    dirty_ = true;
}

void StateStore::Erase(std::string_view module, std::string_view key) {
    Json& modules = doc_["modules"];
    const auto m = modules.find(module);
    if (m == modules.end() || !m->is_object()) return;
    if (m->erase(std::string(key)) > 0) dirty_ = true;
}

} // namespace ipt
