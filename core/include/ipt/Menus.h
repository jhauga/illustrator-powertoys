// Menu items a module adds. Items are added during Register and cannot be
// removed; while the module is disabled they stay in the menu, greyed.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace ipt {

enum class MenuAnchor {
    PreferencesGroup,     // Edit > Preferences (Illustrator > Settings on macOS)
    PowerToysSubmenu,     // Window > PowerToys
    EditCopyColorSubmenu, // Edit > Copy Color, after the paste commands
};

struct MenuState {
    bool enabled = true;
    bool checked = false;
    std::optional<std::string> label; // set to change the item's text
};

struct MenuItemSpec {
    std::string id;      // "<module-id>.<item>", stable: shortcuts are keyed by it
    MenuAnchor anchor = MenuAnchor::PowerToysSubmenu;
    std::string label;   // UTF-8
    std::string submenu; // optional: a submenu of the anchor, by label
    std::function<void()> run;
    std::function<void(MenuState&)> update; // optional
    // Optional default keys, as a keyCombo setting stores them: the primary
    // modifier (Ctrl on Windows, Cmd on macOS) and one letter or digit, with
    // Shift, Alt and (macOS) Ctrl as extras. The person can change it in
    // Edit > Keyboard Shortcuts.
    std::vector<std::string> defaultShortcut;
};

class Menus {
public:
    virtual ~Menus() = default;
    // Only during Register.
    virtual bool Add(MenuItemSpec item) = 0;
    // Runs a PowerToys menu item, any module's, as choosing it would. False
    // for an unknown item or one whose module is off.
    virtual bool RunItem(const std::string& id) = 0;
};

} // namespace ipt
