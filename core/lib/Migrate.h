// Upgrades of settings.json's own layout, by its fileVersion. Each module's
// settings have their own versions, upgraded by IModule::MigrateSettings.
#pragma once

#include <ipt/Json.h>

#include <string>
#include <vector>

namespace ipt {

inline constexpr int kSettingsFileVersion = 1;

// Brings a settings document from fromVersion up to kSettingsFileVersion.
// Notes say what changed. A document newer than this build is left alone.
Json MigrateSettingsFile(Json document, int fromVersion, std::vector<std::string>* notes = nullptr);

} // namespace ipt
