#include <ipt/SettingsSchema.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <regex>
#include <set>

namespace ipt {
namespace {

struct TypeName {
    const char* name;
    SettingType type;
};
const TypeName kTypes[] = {
    { "boolean", SettingType::Boolean }, { "integer", SettingType::Integer },
    { "number", SettingType::Number },   { "enum", SettingType::Enum },
    { "string", SettingType::String },   { "stringList", SettingType::StringList },
    { "path", SettingType::Path },       { "keyCombo", SettingType::KeyCombo },
    { "color", SettingType::Color },
};

const char* const kModifiers[] = { "Ctrl", "Shift", "Alt", "Cmd" };
const char* const kNamedKeys[] = {
    "Space", "Enter", "Tab", "Backspace", "Delete", "Insert", "Home", "End", "PageUp", "PageDown",
    "Up", "Down", "Left", "Right", ",", ".", "/", ";", "'", "[", "]", "\\", "-", "=", "`",
};

size_t Utf8Length(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

bool FullMatch(const std::string& pattern, const std::string& value) {
    try {
        return std::regex_match(value, std::regex(pattern, std::regex::ECMAScript));
    } catch (const std::regex_error&) {
        return false;
    }
}

bool PatternCompiles(const std::string& pattern) {
    try {
        std::regex compiled(pattern, std::regex::ECMAScript);
        return true;
    } catch (const std::regex_error&) {
        return false;
    }
}

std::string Num(double value) {
    if (std::floor(value) == value && std::fabs(value) < 1e15) return std::to_string(static_cast<long long>(value));
    std::string s = std::to_string(value);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

// A folder: absolute (C:\..., \\server\share\..., /...) or under a
// placeholder such as {documents}; no "." or ".." parts. Doubled and trailing
// separators go; Windows paths take backslashes, the others forward slashes.
std::optional<std::string> NormalizeFolder(const std::string& s) {
    std::string prefix;
    std::string rest;
    char separator = '/';
    static const std::regex placeholder(R"(^\{[a-z]+\}(?=$|[\\/]))");
    std::smatch m;
    if (s.size() >= 3 && std::isalpha(static_cast<unsigned char>(s[0])) && s[1] == ':' && (s[2] == '\\' || s[2] == '/')) {
        prefix = std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])))) + ":";
        rest = s.substr(2);
        separator = '\\';
    } else if (s.size() >= 3 && (s[0] == '\\' || s[0] == '/') && s[1] == s[0] && s[2] != '\\' && s[2] != '/') {
        prefix = "\\\\";
        rest = s.substr(2);
        separator = '\\';
    } else if (std::regex_search(s, m, placeholder)) {
        prefix = m[0].str();
        rest = s.substr(prefix.size());
    } else if (!s.empty() && s[0] == '/') {
        rest = s;
    } else {
        return std::nullopt;
    }
    std::string out = prefix;
    std::string part;
    size_t parts = 0;
    const auto flush = [&]() -> bool {
        if (part.empty()) return true;
        if (part == "." || part == "..") return false;
        if (!out.empty() && out.back() != separator) out += separator;
        else if (out.empty()) out += separator;
        out += part;
        part.clear();
        ++parts;
        return true;
    };
    for (char c : rest) {
        if (c == '\\' || c == '/') {
            if (!flush()) return std::nullopt;
        } else {
            part += c;
        }
    }
    if (!flush()) return std::nullopt;
    if (prefix == "\\\\" && parts < 2) return std::nullopt; // a share needs a server and a name
    if (parts == 0) {
        if (separator == '\\') out += '\\'; // C:\ itself
        else if (prefix.empty()) out = "/";
    }
    return out;
}

bool Fail(SettingsError* error, const SettingSpec& spec, const char* code, std::string message) {
    if (error) *error = { spec.key, code, std::move(message) };
    return false;
}

bool CheckRange(const SettingSpec& spec, double v, SettingsError* error) {
    const std::string unit = spec.unit.empty() ? "" : " " + spec.unit;
    if (spec.min && v < *spec.min) {
        return Fail(error, spec, "range", spec.label + " must be at least " + Num(*spec.min) + unit);
    }
    if (spec.max && v > *spec.max) {
        return Fail(error, spec, "range", spec.label + " must be at most " + Num(*spec.max) + unit);
    }
    if (spec.step && *spec.step > 0) {
        const double base = spec.min.value_or(0.0);
        const double n = (v - base) / *spec.step;
        if (std::fabs(n - std::round(n)) > 1e-9 * std::max(1.0, std::fabs(n))) {
            return Fail(error, spec, "step", spec.label + " must be in steps of " + Num(*spec.step));
        }
    }
    return true;
}

bool CheckKeyCombo(const SettingSpec& spec, const Json& value, SettingsError* error) {
    if (!value.is_array()) return Fail(error, spec, "type", spec.label + " must be a list of key names");
    std::set<std::string> seen;
    int keys = 0;
    for (const auto& item : value) {
        if (!item.is_string()) return Fail(error, spec, "type", spec.label + " must be a list of key names");
        const std::string name = item.get<std::string>();
        if (!IsKnownKey(name)) return Fail(error, spec, "key", "\"" + name + "\" is not a key this setting accepts");
        if (!seen.insert(name).second) return Fail(error, spec, "key", "\"" + name + "\" appears twice");
        if (!IsModifierKey(name)) ++keys;
    }
    if (spec.modifiersOnly) {
        if (keys > 0) return Fail(error, spec, "key", spec.label + " takes modifier keys only");
        if (value.empty()) return Fail(error, spec, "key", spec.label + " needs at least one modifier key");
    }
    if (spec.requireKey && !value.empty() && keys != 1) {
        return Fail(error, spec, "key", spec.label + " needs exactly one key besides the modifiers");
    }
    return true;
}

std::optional<SettingType> TypeFromName(const std::string& name) {
    for (const auto& t : kTypes) {
        if (name == t.name) return t.type;
    }
    return std::nullopt;
}

std::optional<double> OptionalNumber(const Json& entry, const char* key) {
    const auto it = entry.find(key);
    if (it == entry.end() || !it->is_number()) return std::nullopt;
    return it->get<double>();
}

std::optional<int> OptionalInt(const Json& entry, const char* key) {
    const auto it = entry.find(key);
    if (it == entry.end() || !it->is_number_integer()) return std::nullopt;
    return it->get<int>();
}

std::string OptionalString(const Json& entry, const char* key) {
    const auto it = entry.find(key);
    return it != entry.end() && it->is_string() ? it->get<std::string>() : std::string();
}

bool OptionalBool(const Json& entry, const char* key) {
    const auto it = entry.find(key);
    return it != entry.end() && it->is_boolean() && it->get<bool>();
}

} // namespace

bool IsModifierKey(std::string_view name) {
    return std::any_of(std::begin(kModifiers), std::end(kModifiers), [&](const char* m) { return name == m; });
}

bool IsKnownKey(std::string_view name) {
    if (IsModifierKey(name)) return true;
    if (name.size() == 1 && ((name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= '0' && name[0] <= '9'))) return true;
    if (name.size() >= 2 && name.size() <= 3 && name[0] == 'F') {
        int n = 0;
        for (size_t i = 1; i < name.size(); ++i) {
            if (name[i] < '0' || name[i] > '9') return false;
            n = n * 10 + (name[i] - '0');
        }
        return n >= 1 && n <= 24;
    }
    return std::any_of(std::begin(kNamedKeys), std::end(kNamedKeys), [&](const char* k) { return name == k; });
}

std::optional<Json> SettingsSchema::Check(const SettingSpec& spec, const Json& value, SettingsError* error) {
    switch (spec.type) {
    case SettingType::Boolean:
        if (!value.is_boolean()) { Fail(error, spec, "type", spec.label + " must be on or off"); return std::nullopt; }
        return value;

    case SettingType::Integer: {
        long long v = 0;
        if (value.is_number_integer()) {
            v = value.get<long long>();
        } else if (value.is_number_float() && std::floor(value.get<double>()) == value.get<double>() &&
                   std::fabs(value.get<double>()) < 9e15) {
            v = static_cast<long long>(value.get<double>());
        } else {
            Fail(error, spec, "type", spec.label + " must be a whole number");
            return std::nullopt;
        }
        if (!CheckRange(spec, static_cast<double>(v), error)) return std::nullopt;
        return Json(v);
    }

    case SettingType::Number: {
        if (!value.is_number()) { Fail(error, spec, "type", spec.label + " must be a number"); return std::nullopt; }
        const double v = value.get<double>();
        if (!std::isfinite(v)) { Fail(error, spec, "type", spec.label + " must be a number"); return std::nullopt; }
        if (!CheckRange(spec, v, error)) return std::nullopt;
        return value;
    }

    case SettingType::Enum:
        for (const auto& option : spec.options) {
            if (option.value == value) return value;
        }
        Fail(error, spec, "option", spec.label + " must be one of the listed choices");
        return std::nullopt;

    case SettingType::String:
    case SettingType::Path: {
        if (!value.is_string()) { Fail(error, spec, "type", spec.label + " must be text"); return std::nullopt; }
        const std::string s = value.get<std::string>();
        if (s.find('\0') != std::string::npos) { Fail(error, spec, "type", spec.label + " must be text"); return std::nullopt; }
        if (spec.type == SettingType::Path && s.empty()) {
            Fail(error, spec, "required", spec.label + " needs a folder");
            return std::nullopt;
        }
        const int limit = spec.maxLength.value_or(spec.type == SettingType::Path ? 32767 : 4096);
        if (Utf8Length(s) > static_cast<size_t>(limit)) {
            Fail(error, spec, "length", spec.label + " must be at most " + std::to_string(limit) + " characters");
            return std::nullopt;
        }
        if (!spec.pattern.empty() && !FullMatch(spec.pattern, s)) {
            Fail(error, spec, "pattern", spec.label + " is not in the expected form");
            return std::nullopt;
        }
        if (spec.type == SettingType::Path) {
            const auto folder = NormalizeFolder(s);
            if (!folder) {
                Fail(error, spec, "path", spec.label + " must be a full folder path, such as one picked with Choose");
                return std::nullopt;
            }
            return Json(*folder);
        }
        return value;
    }

    case SettingType::StringList: {
        if (!value.is_array()) { Fail(error, spec, "type", spec.label + " must be a list"); return std::nullopt; }
        if (spec.maxItems && value.size() > static_cast<size_t>(*spec.maxItems)) {
            Fail(error, spec, "length", spec.label + " holds at most " + std::to_string(*spec.maxItems) + " items");
            return std::nullopt;
        }
        for (const auto& item : value) {
            if (!item.is_string() || Utf8Length(item.get<std::string>()) > 4096) {
                Fail(error, spec, "type", spec.label + " must be a list of text items");
                return std::nullopt;
            }
            if (!spec.itemPattern.empty() && !FullMatch(spec.itemPattern, item.get<std::string>())) {
                Fail(error, spec, "pattern", "\"" + item.get<std::string>() + "\" is not in the expected form");
                return std::nullopt;
            }
        }
        return value;
    }

    case SettingType::KeyCombo:
        if (!CheckKeyCombo(spec, value, error)) return std::nullopt;
        return value;

    case SettingType::Color: {
        static const std::regex hex("^#[0-9A-Fa-f]{6}$");
        if (!value.is_string() || !std::regex_match(value.get<std::string>(), hex)) {
            Fail(error, spec, "pattern", spec.label + " must be a color such as #1A2B3C");
            return std::nullopt;
        }
        return value;
    }
    }
    return std::nullopt;
}

SettingsSchema SettingsSchema::Parse(const Json& entries, std::vector<SettingsError>* errors) {
    SettingsSchema schema;
    const auto problem = [&](const std::string& path, const char* code, std::string message) {
        if (errors) errors->push_back({ path, code, std::move(message) });
    };
    if (!entries.is_array()) {
        problem("settings", "schema", "settings must be a list");
        return schema;
    }
    std::set<std::string> keys;
    for (size_t i = 0; i < entries.size(); ++i) {
        const Json& e = entries[i];
        const std::string at = "settings[" + std::to_string(i) + "]";
        if (!e.is_object()) { problem(at, "schema", "an entry must be an object"); continue; }

        SettingSpec spec;
        spec.key = OptionalString(e, "key");
        static const std::regex keyForm("^[a-z][A-Za-z0-9]*$");
        if (!std::regex_match(spec.key, keyForm)) { problem(at, "schema", "key must be camelCase letters and digits"); continue; }
        if (!keys.insert(spec.key).second) { problem(spec.key, "schema", "key appears twice"); continue; }

        const auto type = TypeFromName(OptionalString(e, "type"));
        if (!type) { problem(spec.key, "schema", "unknown type \"" + OptionalString(e, "type") + "\""); continue; }
        spec.type = *type;
        spec.label = OptionalString(e, "label");
        if (spec.label.empty()) spec.label = spec.key;
        spec.help = OptionalString(e, "help");
        spec.min = OptionalNumber(e, "min");
        spec.max = OptionalNumber(e, "max");
        spec.step = OptionalNumber(e, "step");
        spec.unit = OptionalString(e, "unit");
        spec.control = OptionalString(e, "control");
        spec.maxLength = OptionalInt(e, "maxLength");
        spec.pattern = OptionalString(e, "pattern");
        spec.itemPattern = OptionalString(e, "itemPattern");
        spec.maxItems = OptionalInt(e, "maxItems");
        spec.kind = OptionalString(e, "kind");
        spec.modifiersOnly = OptionalBool(e, "modifiersOnly");
        spec.requireKey = OptionalBool(e, "requireKey");
        spec.experimental = OptionalBool(e, "experimental");
        spec.advanced = OptionalBool(e, "advanced");
        if (const auto it = e.find("visibleWhen"); it != e.end()) spec.visibleWhen = *it;

        if (spec.min && spec.max && *spec.min > *spec.max) { problem(spec.key, "schema", "min is above max"); continue; }
        if (spec.step && *spec.step <= 0) { problem(spec.key, "schema", "step must be above zero"); continue; }
        if ((!spec.pattern.empty() && !PatternCompiles(spec.pattern)) ||
            (!spec.itemPattern.empty() && !PatternCompiles(spec.itemPattern))) {
            problem(spec.key, "schema", "pattern is not a valid regular expression");
            continue;
        }
        if (spec.type == SettingType::Enum) {
            const auto options = e.find("options");
            if (options == e.end() || !options->is_array() || options->empty()) {
                problem(spec.key, "schema", "an enum needs a list of options");
                continue;
            }
            bool ok = true;
            for (const auto& o : *options) {
                if (!o.is_object() || !o.contains("value") || !(o["value"].is_string() || o["value"].is_number())) {
                    ok = false;
                    break;
                }
                spec.options.push_back({ o["value"], o.contains("label") && o["label"].is_string()
                                                         ? o["label"].get<std::string>()
                                                         : o["value"].dump() });
            }
            if (!ok) { problem(spec.key, "schema", "each option needs a string or number value"); continue; }
        }
        if (!spec.visibleWhen.is_null() && !spec.visibleWhen.is_object()) {
            problem(spec.key, "schema", "visibleWhen must be an object");
            continue;
        }

        const auto def = e.find("default");
        if (def == e.end()) { problem(spec.key, "schema", "default is missing"); continue; }
        SettingsError defaultError;
        const auto checked = Check(spec, *def, &defaultError);
        if (!checked) { problem(spec.key, "schema", "default is not valid: " + defaultError.message); continue; }
        spec.defaultValue = *checked;

        schema.entries_.push_back(std::move(spec));
    }

    // visibleWhen may only name keys of the same schema.
    for (auto it = schema.entries_.begin(); it != schema.entries_.end();) {
        bool ok = true;
        if (it->visibleWhen.is_object()) {
            for (const auto& [key, value] : it->visibleWhen.items()) {
                (void)value;
                if (key == it->key || !keys.count(key)) ok = false;
            }
        }
        if (!ok) {
            problem(it->key, "schema", "visibleWhen names a key that is not in this schema");
            it = schema.entries_.erase(it);
        } else {
            ++it;
        }
    }
    return schema;
}

const SettingSpec* SettingsSchema::Find(std::string_view key) const {
    for (const auto& e : entries_) {
        if (e.key == key) return &e;
    }
    return nullptr;
}

Json SettingsSchema::Defaults() const {
    Json out = Json::object();
    for (const auto& e : entries_) out[e.key] = e.defaultValue;
    return out;
}

std::vector<SettingsError> SettingsSchema::ValidatePatch(const Json& patch) const {
    std::vector<SettingsError> errors;
    if (!patch.is_object()) {
        errors.push_back({ "", "type", "a change must be an object of settings" });
        return errors;
    }
    for (const auto& [key, value] : patch.items()) {
        const SettingSpec* spec = Find(key);
        if (!spec) {
            errors.push_back({ key, "unknown", "there is no setting \"" + key + "\"" });
            continue;
        }
        SettingsError error;
        if (!Check(*spec, value, &error)) errors.push_back(error);
    }
    return errors;
}

Json SettingsSchema::Effective(const Json& stored, std::vector<SettingsError>* warnings) const {
    Json out = Defaults();
    if (!stored.is_object()) return out;
    for (const auto& [key, value] : stored.items()) {
        const SettingSpec* spec = Find(key);
        if (!spec) {
            out[key] = value; // unknown keys are kept
            continue;
        }
        SettingsError error;
        if (const auto checked = Check(*spec, value, &error)) {
            out[key] = *checked;
        } else if (warnings) {
            warnings->push_back(error);
        }
    }
    return out;
}

bool SettingsSchema::IsVisible(const SettingSpec& spec, const Json& values) {
    if (!spec.visibleWhen.is_object()) return true;
    for (const auto& [key, wanted] : spec.visibleWhen.items()) {
        const auto it = values.find(key);
        if (it == values.end()) return false;
        if (wanted.is_array()) {
            if (std::find(wanted.begin(), wanted.end(), *it) == wanted.end()) return false;
        } else if (*it != wanted) {
            return false;
        }
    }
    return true;
}

} // namespace ipt
