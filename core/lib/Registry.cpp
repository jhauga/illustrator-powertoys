#include "lib/Registry.h"

#include <exception>
#include <regex>

namespace ipt {

namespace detail {
std::vector<RegisteredModule>& RegisteredModules() {
    static std::vector<RegisteredModule> modules;
    return modules;
}
} // namespace detail

const char* ToString(ModuleState state) {
    switch (state) {
    case ModuleState::Off: return "off";
    case ModuleState::On: return "on";
    case ModuleState::Suspended: return "suspended";
    case ModuleState::SafeMode: return "safeMode";
    case ModuleState::Gated: return "gated";
    case ModuleState::Failed: return "failed";
    }
    return "off";
}

ParsedManifest ParseManifest(const Json& m) {
    ParsedManifest out;
    auto& errors = out.errors;
    if (!m.is_object()) {
        errors.push_back("module.json must be an object");
        return out;
    }
    const auto text = [&](const char* key, bool required) -> std::string {
        const auto it = m.find(key);
        if (it == m.end()) {
            if (required) errors.push_back(std::string(key) + " is missing");
            return {};
        }
        if (!it->is_string()) {
            errors.push_back(std::string(key) + " must be a string");
            return {};
        }
        return it->get<std::string>();
    };
    const auto flag = [&](const char* key) {
        const auto it = m.find(key);
        if (it == m.end()) return false;
        if (!it->is_boolean()) errors.push_back(std::string(key) + " must be true or false");
        return it->is_boolean() && it->get<bool>();
    };

    ModuleInfo& info = out.info;
    info.id = text("id", true);
    static const std::regex idForm("^[a-z][a-z0-9]*(-[a-z0-9]+)*$");
    if (!info.id.empty() && !std::regex_match(info.id, idForm)) errors.push_back("id must be kebab-case");
    if (info.id == "core" || info.id == "test") errors.push_back("id \"" + info.id + "\" is reserved");
    info.name = text("name", true);
    info.summary = text("summary", false);
    info.docs = text("docs", false);
    if (m.contains("stability")) {
        info.stability = text("stability", false);
        if (info.stability != "stable" && info.stability != "beta" && info.stability != "experimental") {
            errors.push_back("stability must be stable, beta or experimental");
        }
    }
    info.unofficial = flag("unofficial");
    info.defaultEnabled = flag("defaultEnabled");
    if (const auto it = m.find("settingsVersion"); it != m.end()) {
        if (!it->is_number_integer() || it->get<int>() < 1) errors.push_back("settingsVersion must be a whole number from 1");
        else info.settingsVersion = it->get<int>();
    }
    if (const auto it = m.find("testedHosts"); it != m.end()) {
        static const std::regex hostForm(R"(^\d+(\.(\d+|x))?(\.(\d+|x))?$)");
        if (!it->is_array()) {
            errors.push_back("testedHosts must be a list");
        } else {
            for (const auto& h : *it) {
                if (!h.is_string() || !std::regex_match(h.get<std::string>(), hostForm)) {
                    errors.push_back("testedHosts entries look like 30.x, 30.8.x or 30.8.2");
                } else {
                    info.testedHosts.push_back(h.get<std::string>());
                }
            }
        }
    }
    if (const auto it = m.find("settings"); it != m.end()) info.settings = *it;
    if (const auto it = m.find("ui"); it != m.end()) {
        if (it->is_object()) info.ui = *it;
        else errors.push_back("ui must be an object");
    }
    // A page of the module's own below its settings form: an ES module in
    // the HTML side's folder, named by a plain relative path.
    if (const auto it = info.ui.find("settingsPage"); it != info.ui.end()) {
        static const std::regex pageForm(R"(^[a-z0-9]+(-[a-z0-9]+)*(/[a-z0-9]+(-[a-z0-9]+)*)*\.js$)");
        if (!it->is_string() || !std::regex_match(it->get<std::string>(), pageForm)) {
            errors.push_back("ui.settingsPage is a relative path to a .js file, such as my-module/settings-page.js");
            info.ui.erase("settingsPage");
        }
    }

    std::vector<SettingsError> schemaErrors;
    out.schema = SettingsSchema::Parse(info.settings, &schemaErrors);
    for (const auto& e : schemaErrors) out.schemaErrors.push_back(e.path + ": " + e.message);
    return out;
}

void Registry::Log(LogLevel level, const std::string& id, const std::string& message) const {
    if (hooks_.log) hooks_.log(level, id, message);
}

TimePoint Registry::Now() const { return hooks_.now ? hooks_.now() : Clock::now(); }

bool Registry::Add(ModuleInfo info, SettingsSchema schema, std::unique_ptr<IModule> module, std::string* error) {
    if (!module) {
        if (error) *error = "no module object";
        return false;
    }
    if (records_.count(info.id)) {
        if (error) *error = "two modules use the id " + info.id;
        return false;
    }
    Record record;
    std::string id = info.id;
    record.info = std::move(info);
    record.schema = std::move(schema);
    record.module = std::move(module);
    records_.emplace(std::move(id), std::move(record));
    return true;
}

void Registry::AttachContext(const std::string& id, ModuleContext* context) {
    if (auto* r = Find(id)) r->context = context;
}

Registry::Record* Registry::Find(std::string_view id) {
    const auto it = records_.find(id);
    return it != records_.end() ? &it->second : nullptr;
}

const Registry::Record* Registry::Find(std::string_view id) const {
    const auto it = records_.find(id);
    return it != records_.end() ? &it->second : nullptr;
}

std::vector<Registry::Record*> Registry::Records() {
    std::vector<Record*> out;
    for (auto& [id, record] : records_) out.push_back(&record);
    return out;
}

void Registry::SetState(Record& record, ModuleState state) {
    if (record.state == state) return;
    record.state = state;
    if (hooks_.stateChanged) hooks_.stateChanged(record.info.id, state);
}

void Registry::RegisterAll() {
    for (auto& [id, record] : records_) {
        if (record.registered || !record.context) continue;
        try {
            record.module->Register(*record.context);
            record.registered = true;
        } catch (const std::exception& e) {
            record.lastError = e.what();
        } catch (...) {
            record.lastError = "unknown exception";
        }
        if (!record.registered) {
            record.statusLevel = StatusLevel::Error;
            record.statusMessage = "Could not start: " + record.lastError;
            Log(LogLevel::Error, id, "Register failed: " + record.lastError);
            SetState(record, ModuleState::Failed);
        }
    }
}

Registry::EnableResult Registry::Enable(const std::string& id, const GateContext& gate) {
    Record* record = Find(id);
    if (!record) return { false, ModuleState::Off, "unknown module" };
    if (record->state == ModuleState::On) return { true, ModuleState::On, {} };
    if (record->state == ModuleState::Failed || !record->registered || !record->context) {
        return { false, record->state, "the module failed to start this session" };
    }
    if (gate.safeMode) {
        SetState(*record, ModuleState::SafeMode);
        return { false, ModuleState::SafeMode, "safe mode" };
    }
    if (record->info.unofficial && gate.host && !HostIsTested(record->info.testedHosts, *gate.host) &&
        !gate.allowUntestedHosts && !(gate.hostConfirmed && gate.hostConfirmed(id))) {
        SetState(*record, ModuleState::Gated);
        return { false, ModuleState::Gated, "not tested with Illustrator " + gate.host->ToString() };
    }

    std::string failure;
    try {
        record->module->Enable(*record->context);
    } catch (const std::exception& e) {
        failure = e.what();
    } catch (...) {
        failure = "unknown exception";
    }
    if (!failure.empty()) {
        Log(LogLevel::Error, id, "Enable failed: " + failure);
        record->lastError = failure;
        try {
            record->module->Disable(*record->context); // undo whatever Enable got done
        } catch (...) {
        }
        if (hooks_.cleanup) hooks_.cleanup(id);
        record->statusLevel = StatusLevel::Error;
        record->statusMessage = "Could not switch on: " + failure;
        const bool exhausted = record->budget.Record(Now());
        SetState(*record, exhausted ? ModuleState::Suspended : ModuleState::Off);
        return { false, record->state, failure };
    }
    if (record->statusLevel == StatusLevel::Error && record->state != ModuleState::On) {
        record->statusLevel = StatusLevel::Ok;
        record->statusMessage.clear();
    }
    SetState(*record, ModuleState::On);
    return { true, ModuleState::On, {} };
}

bool Registry::Disable(const std::string& id) {
    Record* record = Find(id);
    if (!record) return false;
    if (record->state == ModuleState::On) {
        try {
            record->module->Disable(*record->context);
        } catch (const std::exception& e) {
            Log(LogLevel::Error, id, std::string("Disable failed: ") + e.what());
        } catch (...) {
            Log(LogLevel::Error, id, "Disable failed with an unknown exception");
        }
        if (hooks_.cleanup) hooks_.cleanup(id);
    }
    if (record->state == ModuleState::On || record->state == ModuleState::SafeMode ||
        record->state == ModuleState::Gated || record->state == ModuleState::Suspended) {
        SetState(*record, ModuleState::Off);
    }
    return true;
}

void Registry::ShutdownAll() {
    for (auto& [id, record] : records_) {
        if (!record.registered) continue;
        try {
            record.module->Shutdown(*record.context);
        } catch (const std::exception& e) {
            Log(LogLevel::Error, id, std::string("Shutdown failed: ") + e.what());
        } catch (...) {
            Log(LogLevel::Error, id, "Shutdown failed with an unknown exception");
        }
    }
}

bool Registry::IsActive(std::string_view id) const {
    const Record* record = Find(id);
    return record && record->state == ModuleState::On;
}

void Registry::Suspend(Record& record) {
    try {
        record.module->Disable(*record.context);
    } catch (...) {
    }
    if (hooks_.cleanup) hooks_.cleanup(record.info.id);
    record.statusLevel = StatusLevel::Error;
    record.statusMessage = "Switched off after repeated errors: " + record.lastError;
    Log(LogLevel::Error, record.info.id, "suspended for this session after repeated errors");
    SetState(record, ModuleState::Suspended);
}

void Registry::RecordFailure(const std::string& id, std::string_view what, const std::string& message) {
    Record* record = Find(id);
    if (!record) return;
    record->lastError = message;
    Log(LogLevel::Error, id, std::string(what) + " failed: " + message);
    record->statusLevel = StatusLevel::Error;
    record->statusMessage = std::string(what) + " failed: " + message;
    if (record->budget.Record(Now()) && record->state == ModuleState::On) Suspend(*record);
}

bool Registry::Invoke(const std::string& id, std::string_view what, const std::function<void()>& fn, bool requireActive) {
    Record* record = Find(id);
    if (!record || (requireActive && record->state != ModuleState::On)) return false;
    try {
        fn();
        return true;
    } catch (const std::exception& e) {
        RecordFailure(id, what, e.what());
    } catch (...) {
        RecordFailure(id, what, "unknown exception");
    }
    return false;
}

void Registry::SetStatus(const std::string& id, StatusLevel level, std::string message) {
    if (Record* record = Find(id)) {
        record->statusLevel = level;
        record->statusMessage = std::move(message);
    }
}

void Registry::ResetBudget(const std::string& id) {
    if (Record* record = Find(id)) {
        record->budget.Reset();
        if (record->state == ModuleState::Suspended) SetState(*record, ModuleState::Off);
    }
}

} // namespace ipt
