#include "host/MenuHost.h"

#include "AIMenuGroups.h"
#include "IAIUnicodeString.h"

namespace ipt::host {
namespace {
constexpr const char* kPrefix = "IllustratorPowerToys ";

#ifdef _WIN32
constexpr const char* kPrimary = "Ctrl";
#else
constexpr const char* kPrimary = "Cmd";
#endif

// SetItemCmd takes the character and flags; the primary modifier is implied.
bool ToItemCmd(const std::vector<std::string>& keys, char& cmdChar, ai::int16& modifiers, std::string& why) {
    bool primary = false;
    cmdChar = 0;
    modifiers = 0;
    for (const auto& k : keys) {
        if (k == kPrimary) primary = true;
        else if (k == "Shift") modifiers |= kMenuItemCmdShiftModifier;
        else if (k == "Alt") modifiers |= kMenuItemCmdOptionModifier;
        else if (k == "Ctrl") modifiers |= kMenuItemCmdControlModifier; // Control, on macOS
        else if (k.size() == 1 && ((k[0] >= 'A' && k[0] <= 'Z') || (k[0] >= '0' && k[0] <= '9'))) cmdChar = k[0];
        else {
            why = "\"" + k + "\" cannot be a default menu shortcut";
            return false;
        }
    }
    if (!primary || !cmdChar) {
        why = std::string("a default menu shortcut needs ") + kPrimary + " and one letter or digit";
        return false;
    }
    return true;
}
} // namespace

void MenuHost::Init(SPPluginRef self, AIMenuSuite* menu, Hooks hooks) {
    self_ = self;
    menu_ = menu;
    hooks_ = std::move(hooks);
}

const char* MenuHost::Keep(std::string text) {
    strings_.push_back(std::move(text));
    return strings_.back().c_str();
}

bool MenuHost::CreatePowerToysSubmenu() {
    if (powerToysGroup_) return true;
    AIPlatformAddMenuItemDataUS data;
    data.groupName = kWindowUtilsMenuGroup;
    data.itemText = ai::UnicodeString::FromUTF8("PowerToys");
    AIMenuItemHandle parent = nullptr;
    AIErr error = menu_->AddMenuItem(self_, Keep(std::string(kPrefix) + "Window Submenu"), &data, kMenuItemNoOptions, &parent);
    AIMenuGroup group = nullptr;
    const char* name = Keep(std::string(kPrefix) + "Menu Group");
    if (!error) error = menu_->AddMenuGroupAsSubMenu(name, kMenuGroupNoOptions, parent, &group);
    if (error) {
        if (hooks_.log) hooks_.log(LogLevel::Error, "core", "could not create Window > PowerToys (error " + std::to_string(error) + ")");
        return false;
    }
    powerToysGroup_ = name;
    return true;
}

const char* MenuHost::CopyColorGroup() {
    if (copyColorGroup_ || copyColorFailed_) return copyColorGroup_;
    // After Paste in Front, Paste in Back and Paste in Place; the Edit
    // menu's own group if that one takes no items.
    std::string why;
    for (const char* parentGroup : { kPasteUtilsMenuGroup, kEditMenuGroup }) {
        AIPlatformAddMenuItemDataUS data;
        data.groupName = parentGroup;
        data.itemText = ai::UnicodeString::FromUTF8("Copy Color");
        AIMenuItemHandle parent = nullptr;
        const std::string key = std::string(kPrefix) + "Copy Color Submenu " + parentGroup;
        AIErr error = menu_->AddMenuItem(self_, Keep(key), &data, kMenuItemNoOptions, &parent);
        if (error || !parent) {
            why += std::string(" AddMenuItem in \"") + parentGroup + "\" failed (error " + std::to_string(error) + ");";
            continue;
        }
        AIMenuGroup group = nullptr;
        const char* name = Keep(std::string(kPrefix) + "Copy Color Group");
        error = menu_->AddMenuGroupAsSubMenu(name, kMenuGroupNoOptions, parent, &group);
        if (error) {
            why += std::string(" AddMenuGroupAsSubMenu failed (error ") + std::to_string(error) + ");";
            menu_->RemoveMenuItem(parent);
            continue;
        }
        copyColorGroup_ = name;
        return name;
    }
    copyColorFailed_ = true;
    if (hooks_.log) hooks_.log(LogLevel::Error, "core", "could not create Edit > Copy Color:" + why);
    return nullptr;
}

const char* MenuHost::GroupFor(MenuAnchor anchor, const std::string& submenu) {
    const char* base = anchor == MenuAnchor::PreferencesGroup ? kPrefsMenuGroup
                       : anchor == MenuAnchor::EditCopyColorSubmenu ? CopyColorGroup()
                                                                    : powerToysGroup_;
    if (!base || submenu.empty()) return base;

    const std::string key = std::string(base) + "/" + submenu;
    if (const auto it = submenus_.find(key); it != submenus_.end()) return it->second;

    // Short names, from the anchor and the label: names built from the full
    // group path were refused.
    const char* where = anchor == MenuAnchor::PreferencesGroup ? "Preferences "
                        : anchor == MenuAnchor::EditCopyColorSubmenu ? "Copy Color "
                                                                     : "Window ";
    const std::string stem = std::string(kPrefix) + where + submenu;
    AIPlatformAddMenuItemDataUS data;
    data.groupName = base;
    data.itemText = ai::UnicodeString::FromUTF8(submenu);
    AIMenuItemHandle parent = nullptr;
    AIErr error = menu_->AddMenuItem(self_, Keep(stem + " Submenu"), &data, kMenuItemNoOptions, &parent);
    const char* name = Keep(stem + " Group");
    AIMenuGroup group = nullptr;
    const char* step = "AddMenuItem";
    if (!error) {
        step = "AddMenuGroupAsSubMenu";
        error = menu_->AddMenuGroupAsSubMenu(name, kMenuGroupNoOptions, parent, &group);
    }
    if (error) {
        if (hooks_.log) {
            hooks_.log(LogLevel::Error, "core", "could not create the submenu \"" + submenu + "\": " + step + " failed (error " +
                                                    std::to_string(error) + ")");
        }
        return nullptr;
    }
    submenus_[key] = name;
    return name;
}

bool MenuHost::Add(const std::string& owner, const MenuItemSpec& spec) {
    const auto refuse = [&](const std::string& why) {
        if (hooks_.log) hooks_.log(LogLevel::Error, owner, "menu item " + spec.id + " not added: " + why);
        return false;
    };
    if (sealed_) return refuse("menu items can only be added while starting up");
    if (spec.id.compare(0, owner.size() + 1, owner + ".") != 0) return refuse("its id must start with \"" + owner + ".\"");
    if (spec.label.empty() || !spec.run) return refuse("it needs a label and a run handler");
    for (const auto& item : items_) {
        if (item.spec.id == spec.id) return refuse("the id is taken");
    }
    const char* group = GroupFor(spec.anchor, spec.submenu);
    if (!group) return refuse("its menu could not be created");

    Item item;
    item.owner = owner;
    item.spec = spec;
    item.shortcutKey = std::string(kPrefix) + spec.id;
    item.shownLabel = spec.label;
    AIPlatformAddMenuItemDataUS data;
    data.groupName = group;
    data.itemText = ai::UnicodeString::FromUTF8(spec.label);
    const AIErr error = menu_->AddMenuItem(self_, Keep(item.shortcutKey), &data, kMenuItemWantsUpdateOption, &item.handle);
    if (error || !item.handle) return refuse("AddMenuItem failed (error " + std::to_string(error) + ")");
    if (!spec.defaultShortcut.empty()) {
        char cmdChar = 0;
        ai::int16 modifiers = 0;
        std::string why;
        if (!ToItemCmd(spec.defaultShortcut, cmdChar, modifiers, why)) {
            if (hooks_.log) hooks_.log(LogLevel::Warn, owner, spec.id + ": " + why);
        } else if (const AIErr e = menu_->SetItemCmd(item.handle, cmdChar, modifiers); e && hooks_.log) {
            hooks_.log(LogLevel::Warn, owner, spec.id + ": SetItemCmd failed (error " + std::to_string(e) + ")");
        }
    }
    items_.push_back(std::move(item));
    return true;
}

bool MenuHost::Go(AIMenuItemHandle handle) {
    for (const auto& item : items_) {
        if (item.handle != handle) continue;
        if (hooks_.isActive && !hooks_.isActive(item.owner)) return true;
        if (hooks_.invoke) hooks_.invoke(item.owner, "menu", item.spec.run);
        else item.spec.run();
        return true;
    }
    return false;
}

bool MenuHost::RunItem(const std::string& id) {
    for (const auto& item : items_) {
        if (item.spec.id != id) continue;
        if (hooks_.isActive && !hooks_.isActive(item.owner)) return false;
        return Go(item.handle);
    }
    return false;
}

bool MenuHost::Run(const std::string& id) {
    for (const auto& item : items_) {
        if (item.spec.id == id) return Go(item.handle);
    }
    return false;
}

Json MenuHost::Describe(const std::string& id) const {
    for (const auto& item : items_) {
        if (item.spec.id != id) continue;
        AIMenuGroup group = nullptr;
        const char* groupName = nullptr;
        if (menu_->GetItemMenuGroup(item.handle, &group) == kNoErr && group) menu_->GetMenuGroupName(group, &groupName);
        ai::UnicodeString text;
        menu_->GetItemText(item.handle, text);
        ai::int16 cmdChar = 0;
        ai::int16 modifiers = 0;
        menu_->GetItemCmd(item.handle, &cmdChar, &modifiers);
        std::string key = cmdChar > 0 && cmdChar < 128 ? std::string(1, static_cast<char>(cmdChar)) : std::string();
        return Json{ { "id", id }, { "owner", item.owner }, { "group", groupName ? groupName : "" }, { "text", text.as_UTF8() },
                     { "preferencesGroup", groupName && std::string(groupName) == kPrefsMenuGroup },
                     // GetItemCmd does not report every modifier SetItemCmd took;
                     // on Windows the item's text ends with the whole key.
                     { "cmdChar", key },
                     { "modifiers", modifiers } };
    }
    return nullptr;
}

bool MenuHost::Update(AIMenuItemHandle handle) {
    for (auto& item : items_) {
        if (item.handle != handle) continue;
        MenuState state;
        state.enabled = !hooks_.isActive || hooks_.isActive(item.owner);
        if (state.enabled && item.spec.update) {
            const auto update = [&] { item.spec.update(state); };
            if (hooks_.invoke) hooks_.invoke(item.owner, "menu update", update);
            else update();
        }
        if (state.enabled) menu_->EnableItem(handle);
        else menu_->DisableItem(handle);
        menu_->CheckItem(handle, state.checked);
        if (state.label && *state.label != item.shownLabel) {
            menu_->SetItemText(handle, ai::UnicodeString::FromUTF8(*state.label));
            item.shownLabel = *state.label;
        }
        return true;
    }
    return false;
}

} // namespace ipt::host
