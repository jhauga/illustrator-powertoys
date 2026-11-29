// The settings descriptor in module.json: a small schema the core validates
// in C++ and the settings window renders with no build step.
#pragma once

#include <ipt/Json.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

enum class SettingType { Boolean, Integer, Number, Enum, String, StringList, Path, KeyCombo, Color };

struct SettingOption {
    Json value;
    std::string label;
};

struct SettingSpec {
    std::string key;
    SettingType type = SettingType::Boolean;
    std::string label;
    Json defaultValue;
    std::string help;
    // integer, number
    std::optional<double> min, max, step;
    std::string unit;
    // enum
    std::vector<SettingOption> options;
    std::string control; // "radio" or "select"
    // string, stringList
    std::optional<int> maxLength;
    std::string pattern;     // must match the whole value (ECMAScript syntax)
    std::string itemPattern; // stringList items
    std::optional<int> maxItems;
    // path
    std::string kind; // "folder"
    // keyCombo
    bool modifiersOnly = false;
    bool requireKey = false;
    // every type
    Json visibleWhen; // null or {"key": value or [values]}
    bool experimental = false;
    bool advanced = false;
};

// A problem with a value or with the schema itself, by key path.
struct SettingsError {
    std::string path;
    std::string code; // invalid, unknown, type, range, pattern, ...
    std::string message;
};

class SettingsSchema {
public:
    // Parses the "settings" array of a module.json. Problems with the schema
    // itself go to errors; entries with problems are left out.
    static SettingsSchema Parse(const Json& entries, std::vector<SettingsError>* errors = nullptr);

    const std::vector<SettingSpec>& Entries() const { return entries_; }
    const SettingSpec* Find(std::string_view key) const;

    // Every key with its default.
    Json Defaults() const;

    // The value as stored (an integral 3.0 for an integer becomes 3), or
    // nothing when it does not fit the spec.
    static std::optional<Json> Check(const SettingSpec& spec, const Json& value, SettingsError* error = nullptr);

    // A change from the settings window: an object of keys to new values.
    // Every key must be in the schema, and every value valid.
    std::vector<SettingsError> ValidatePatch(const Json& patch) const;

    // What the module sees: defaults, replaced by every stored value that is
    // valid; invalid ones are reported and keep the default; keys the schema
    // does not know are kept, since a newer build may have written them.
    Json Effective(const Json& stored, std::vector<SettingsError>* warnings = nullptr) const;

    // Whether an entry's visibleWhen conditions hold for these values.
    static bool IsVisible(const SettingSpec& spec, const Json& values);

private:
    std::vector<SettingSpec> entries_;
};

// Key names stored for keyCombo settings, independent of keyboard layout.
bool IsModifierKey(std::string_view name);
bool IsKnownKey(std::string_view name);

} // namespace ipt
