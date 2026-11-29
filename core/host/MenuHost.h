// Menus: Window > PowerToys, the Preferences item, and module items under
// those anchors. Items are added during startup only, and stay in the menu,
// greyed, while their module is off.
#pragma once

#include <ipt/Json.h>
#include <ipt/Log.h>
#include <ipt/Menus.h>

#include "AIMenu.h"
#include "SPAccess.h"

#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ipt::host {

class MenuHost {
public:
    struct Hooks {
        std::function<bool(const std::string& owner)> isActive;
        std::function<void(const std::string& owner, const char* what, const std::function<void()>& call)> invoke;
        std::function<void(LogLevel level, const std::string& owner, const std::string& message)> log;
    };

    void Init(SPPluginRef self, AIMenuSuite* menu, Hooks hooks);
    // Window > PowerToys, as a submenu of Window's top group.
    bool CreatePowerToysSubmenu();
    // Edit > Copy Color, made the first time an item asks for it.
    const char* CopyColorGroup();
    // owner "core" for the core's own items.
    bool Add(const std::string& owner, const MenuItemSpec& item);
    // After startup the SDK takes no more menu items.
    void Seal() { sealed_ = true; }

    // Messages; false when the item is not ours.
    bool Go(AIMenuItemHandle handle);
    bool Update(AIMenuItemHandle handle);

    size_t Count() const { return items_.size(); }
    // Runs an item as if chosen from the menu (test hooks). False if unknown.
    bool Run(const std::string& id);
    // As Run, but false when the item's module is off.
    bool RunItem(const std::string& id);
    // Where an item sits and what it shows (test hooks); null if unknown.
    Json Describe(const std::string& id) const;

private:
    struct Item {
        std::string owner;
        MenuItemSpec spec;
        AIMenuItemHandle handle = nullptr;
        std::string shortcutKey; // the keyboard shortcut dictionary key
        std::string shownLabel;
    };
    const char* GroupFor(MenuAnchor anchor, const std::string& submenu);
    const char* Keep(std::string text); // the SDK keeps pointers to group names

    SPPluginRef self_ = nullptr;
    AIMenuSuite* menu_ = nullptr;
    Hooks hooks_;
    bool sealed_ = false;
    const char* powerToysGroup_ = nullptr;
    const char* copyColorGroup_ = nullptr;
    bool copyColorFailed_ = false;
    std::deque<std::string> strings_;
    std::map<std::string, const char*> submenus_; // "anchor/label" -> group name
    std::vector<Item> items_;
};

} // namespace ipt::host
