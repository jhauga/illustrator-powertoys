#include "lib/Migrate.h"

namespace ipt {

Json MigrateSettingsFile(Json document, int fromVersion, std::vector<std::string>* notes) {
    if (!document.is_object()) document = Json::object();
    if (fromVersion >= kSettingsFileVersion) return document;

    // Version 0 is a file with no fileVersion: the layout of version 1, from
    // before the field existed. Later upgrades add a step here each, in order.
    if (fromVersion < 1) {
        if (!document.contains("modules") || !document["modules"].is_object()) document["modules"] = Json::object();
        if (!document.contains("core") || !document["core"].is_object()) document["core"] = Json::object();
        if (notes) notes->push_back("settings file upgraded to layout 1");
    }
    document["fileVersion"] = kSettingsFileVersion;
    return document;
}

} // namespace ipt
