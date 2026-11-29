// The Command Palette's list of commands, without the SDK. Native commands
// come from the catalog made from the SDK at build time (module.cmake); the
// menu items Illustrator lists give the labels it shows now, the shortcuts
// and the enabled state where a menu item has the same key, and every other
// command a plug-in adds (spike S2).
#pragma once

#include <ipt/Json.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ipt::command_palette {

struct NativeEntry {
    std::string id;    // what app.executeMenuCommand takes
    std::string title; // the last part of its menu path
    std::string path;  // the rest: "View > Rulers"
};

// [["ruler", "View:Rulers:Show Rulers"], ...]; malformed rows are skipped,
// and so is Help > Debug, which Illustrator's menus do not show.
std::vector<NativeEntry> ParseCatalog(const Json& compact);

struct ItemText {
    std::string title;
    std::string shortcut;
};

// A menu item's text as Illustrator keeps it: "&Print... \bCtrl+P" is the
// title "Print..." and the shortcut "Ctrl+P"; "&&" is a literal "&".
ItemText SplitItemText(std::string_view text);

// A menu item as AIMenuSuite reads it.
struct MenuItem {
    std::string key;   // its keyboard-shortcut dictionary key
    std::string text;  // with its & marks and the shortcut
    std::string group; // the menu group's name
    bool enabled = true;
    bool checked = false;
};

enum class Source { Native, PowerToys, Plugin };
const char* SourceName(Source source);

struct Command {
    std::string id;    // unique in the list: the native id, "powertoys:<item id>" or "item:<key>"
    std::string key;   // what runs it: the native id, the PowerToys item id or the item's key
    std::string title;
    std::string path;  // where it sits in the menus, "View > Rulers"
    std::string shortcut;
    bool enabled = true;
    bool checked = false;
    bool hasState = false; // a menu item said whether it is enabled
    Source source = Source::Native;
};

struct MergeOptions {
    bool includePlugins = true;
    std::string selfItem = "command-palette.show"; // the palette's own item is not listed
};

// Native commands first, in catalog order, then the other menu items that
// run something.
std::vector<Command> Merge(const std::vector<NativeEntry>& natives, const std::vector<MenuItem>& items,
                           const MergeOptions& options = {});

// A menu group's place in the menus, in words: PowerToys' own groups by
// what they are, "Window/Swatch Libraries" as "Window > Swatch Libraries".
std::string GroupPath(std::string_view group);

// Whether a menu item that is no native command still runs something:
// separators, submenu parents and placeholders do not.
bool RunsSomething(const MenuItem& item);

// Most recent first, each id once, at most max.
std::vector<std::string> PushRecent(std::vector<std::string> recents, const std::string& id, std::size_t max);

} // namespace ipt::command_palette
