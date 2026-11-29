#include <catch2/catch_test_macros.hpp>

#include <ipt/SettingsSchema.h>

using namespace ipt;

namespace {

const Json kSchema = Json::parse(R"([
  { "key": "on", "type": "boolean", "label": "On", "default": true },
  { "key": "count", "type": "integer", "label": "Count", "min": 1, "max": 30, "default": 12 },
  { "key": "multiplier", "type": "number", "label": "Speed multiplier", "min": 1, "max": 5, "step": 0.25,
    "default": 2, "unit": "x" },
  { "key": "mode", "type": "enum", "label": "Mode", "control": "radio",
    "options": [ { "value": "modifier", "label": "While keys are held" }, { "value": "acceleration" } ],
    "default": "modifier" },
  { "key": "name", "type": "string", "label": "Name", "maxLength": 5, "pattern": "[a-z]+", "default": "abc" },
  { "key": "allow", "type": "stringList", "label": "Allowlist", "maxItems": 2, "itemPattern": "[A-Za-z *]+",
    "default": [] },
  { "key": "folder", "type": "path", "kind": "folder", "label": "Folder", "default": "{documents}/Snapshots" },
  { "key": "keys", "type": "keyCombo", "label": "Keys", "modifiersOnly": true, "default": ["Ctrl"],
    "visibleWhen": { "mode": "modifier" } },
  { "key": "shortcut", "type": "keyCombo", "label": "Shortcut", "requireKey": true, "default": [] },
  { "key": "color", "type": "color", "label": "Color", "default": "#FF00FF", "advanced": true },
  { "key": "beta", "type": "boolean", "label": "Beta", "default": false, "experimental": true,
    "visibleWhen": { "mode": ["modifier", "acceleration"] } }
])");

SettingsSchema Parsed() {
    std::vector<SettingsError> errors;
    SettingsSchema schema = SettingsSchema::Parse(kSchema, &errors);
    REQUIRE(errors.empty());
    return schema;
}

bool Valid(const SettingsSchema& schema, const char* key, const Json& value) {
    return SettingsSchema::Check(*schema.Find(key), value).has_value();
}

} // namespace

TEST_CASE("schema defaults", "[schema]") {
    const SettingsSchema schema = Parsed();
    REQUIRE(schema.Entries().size() == 11);
    const Json d = schema.Defaults();
    CHECK(d["count"] == 12);
    CHECK(d["mode"] == "modifier");
    CHECK(d["keys"] == Json::array({ "Ctrl" }));
    CHECK(d["folder"] == "{documents}/Snapshots");
}

TEST_CASE("every type and constraint", "[schema]") {
    const SettingsSchema schema = Parsed();
    CHECK(Valid(schema, "on", false));
    CHECK_FALSE(Valid(schema, "on", 1));

    CHECK(Valid(schema, "count", 30));
    CHECK(Valid(schema, "count", 3.0)); // integral floats are accepted...
    CHECK(SettingsSchema::Check(*schema.Find("count"), 3.0)->is_number_integer()); // ...and stored as integers
    CHECK_FALSE(Valid(schema, "count", 31));
    CHECK_FALSE(Valid(schema, "count", 0));
    CHECK_FALSE(Valid(schema, "count", 2.5));
    CHECK_FALSE(Valid(schema, "count", "3"));

    CHECK(Valid(schema, "multiplier", 2.75));
    CHECK_FALSE(Valid(schema, "multiplier", 2.6)); // off the 0.25 step
    CHECK_FALSE(Valid(schema, "multiplier", 5.25));

    CHECK(Valid(schema, "mode", "acceleration"));
    CHECK_FALSE(Valid(schema, "mode", "other"));

    CHECK(Valid(schema, "name", "abcde"));
    CHECK_FALSE(Valid(schema, "name", "abcdef")); // over maxLength
    CHECK_FALSE(Valid(schema, "name", "ab1"));    // the pattern covers the whole value

    CHECK(Valid(schema, "allow", Json::array({ "Brand *" })));
    CHECK_FALSE(Valid(schema, "allow", Json::array({ "a", "b", "c" })));
    CHECK_FALSE(Valid(schema, "allow", Json::array({ "Brand_1" })));

    CHECK(Valid(schema, "folder", "C:\\Users\\you\\Snapshots"));
    CHECK_FALSE(Valid(schema, "folder", ""));
    CHECK_FALSE(Valid(schema, "folder", "Snapshots"));          // relative
    CHECK_FALSE(Valid(schema, "folder", "C:\\Users\\..\\Windows")); // no .. parts
    CHECK_FALSE(Valid(schema, "folder", "\\\\server"));           // a share needs a name

    CHECK(Valid(schema, "keys", Json::array({ "Shift", "Ctrl" })));
    CHECK_FALSE(Valid(schema, "keys", Json::array({ "Ctrl", "A" })));   // modifiers only
    CHECK_FALSE(Valid(schema, "keys", Json::array()));                  // at least one
    CHECK_FALSE(Valid(schema, "keys", Json::array({ "Ctrl", "Ctrl" }))); // no repeats
    CHECK_FALSE(Valid(schema, "keys", Json::array({ "Win" })));

    CHECK(Valid(schema, "shortcut", Json::array()));
    CHECK(Valid(schema, "shortcut", Json::array({ "Ctrl", "Shift", "P" })));
    CHECK(Valid(schema, "shortcut", Json::array({ "F5" })));
    CHECK_FALSE(Valid(schema, "shortcut", Json::array({ "Ctrl" })));       // needs one key
    CHECK_FALSE(Valid(schema, "shortcut", Json::array({ "Ctrl", "P", "Q" })));
    CHECK_FALSE(Valid(schema, "shortcut", Json::array({ "F25" })));

    CHECK(Valid(schema, "color", "#1a2B3c"));
    CHECK_FALSE(Valid(schema, "color", "#1A2B3"));
    CHECK_FALSE(Valid(schema, "color", "red"));
}

TEST_CASE("folder paths are stored normalized", "[schema]") {
    const SettingsSchema schema = Parsed();
    const SettingSpec& folder = *schema.Find("folder");
    const auto stored = [&](const char* value) {
        const auto out = SettingsSchema::Check(folder, Json(value));
        return out ? out->get<std::string>() : std::string("(refused)");
    };
    CHECK(stored("c:/Users/you//Snapshots/") == "C:\\Users\\you\\Snapshots");
    CHECK(stored("C:\\") == "C:\\");
    CHECK(stored("\\\\server\\share\\Snapshots\\") == "\\\\server\\share\\Snapshots");
    CHECK(stored("/Users/you/Documents//Snapshots/") == "/Users/you/Documents/Snapshots");
    CHECK(stored("/") == "/");
    CHECK(stored("{documents}/Illustrator PowerToys/Snapshots") == "{documents}/Illustrator PowerToys/Snapshots");
    CHECK(stored("{documents}\\Snapshots\\") == "{documents}/Snapshots");
    CHECK(stored("{documents}") == "{documents}");
    CHECK(stored("{documentsX}/a") == "(refused)");
    CHECK(stored("./Snapshots") == "(refused)");
}

TEST_CASE("visibleWhen, experimental and advanced", "[schema]") {
    const SettingsSchema schema = Parsed();
    const SettingSpec& keys = *schema.Find("keys");
    CHECK(SettingsSchema::IsVisible(keys, Json{ { "mode", "modifier" } }));
    CHECK_FALSE(SettingsSchema::IsVisible(keys, Json{ { "mode", "acceleration" } }));
    CHECK(SettingsSchema::IsVisible(*schema.Find("beta"), Json{ { "mode", "acceleration" } }));
    CHECK(SettingsSchema::IsVisible(*schema.Find("count"), Json::object()));
    CHECK(schema.Find("beta")->experimental);
    CHECK(schema.Find("color")->advanced);
    CHECK_FALSE(schema.Find("count")->advanced);
}

TEST_CASE("a patch is checked key by key", "[schema]") {
    const SettingsSchema schema = Parsed();
    CHECK(schema.ValidatePatch(Json{ { "count", 5 }, { "mode", "acceleration" } }).empty());
    const auto errors = schema.ValidatePatch(Json{ { "count", 99 }, { "nope", 1 } });
    REQUIRE(errors.size() == 2);
    CHECK(errors[0].path == "count");
    CHECK(errors[0].code == "range");
    CHECK(errors[0].message == "Count must be at most 30");
    CHECK(errors[1].path == "nope");
    CHECK(errors[1].code == "unknown");
    CHECK_FALSE(schema.ValidatePatch(Json::array()).empty());
}

TEST_CASE("effective values keep unknown keys and replace invalid ones", "[schema]") {
    const SettingsSchema schema = Parsed();
    std::vector<SettingsError> warnings;
    const Json effective = schema.Effective(Json{ { "count", 99 }, { "mode", "acceleration" }, { "fromNewer", 1 } }, &warnings);
    CHECK(effective["count"] == 12);
    CHECK(effective["mode"] == "acceleration");
    CHECK(effective["fromNewer"] == 1);
    REQUIRE(warnings.size() == 1);
    CHECK(warnings[0].path == "count");
}

TEST_CASE("schema mistakes are reported and the entry left out", "[schema]") {
    std::vector<SettingsError> errors;
    const SettingsSchema schema = SettingsSchema::Parse(Json::parse(R"([
      { "key": "ok", "type": "boolean", "default": true },
      { "key": "ok", "type": "boolean", "default": true },
      { "key": "noDefault", "type": "integer" },
      { "key": "badDefault", "type": "integer", "min": 1, "default": 0 },
      { "key": "badType", "type": "date", "default": 1 },
      { "key": "Bad-Key", "type": "boolean", "default": true },
      { "key": "badEnum", "type": "enum", "default": "a" },
      { "key": "badPattern", "type": "string", "pattern": "(", "default": "" },
      { "key": "badWhen", "type": "boolean", "default": true, "visibleWhen": { "missing": true } }
    ])"), &errors);
    CHECK(schema.Entries().size() == 1);
    CHECK(errors.size() == 8);
}
