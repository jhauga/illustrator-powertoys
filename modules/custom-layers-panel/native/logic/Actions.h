// What the panel's clicks and renames do, without the SDK: the eye and lock
// columns (Alt-click for all the others), the undo step's name, and which
// names a row takes.
#pragma once

#include "Tree.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ipt::layers_panel {

enum class Column { Visible, Locked };

// "visible" or "locked"; nullopt for anything else.
std::optional<Column> ColumnNamed(const std::string& name);

// A row's state in a column, as "on": visible, or unlocked.
bool On(const Node& n, Column column);

// Alt-click on a row's eye or lock, given every row under the same parent
// (on is visible, or unlocked, as On says): the clicked row stays on and
// every other turns off, unless every other is off already, when they all
// turn on. As the native panel does.
struct Others {
    std::vector<bool> on; // what each row becomes
    bool offOthers = true; // true: the others go off; false: all come on
};
Others AltClick(const std::vector<bool>& on, std::size_t clicked);

// The undo step's name, after "Undo " and "Redo ": "PowerToys: Hide",
// "PowerToys: Show All", "PowerToys: Lock Others" and so on.
std::string Label(Column column, bool on, bool others);
std::string RenameLabel();
std::string PowerRenameLabel();

// Why a name cannot be given to a row of this kind, or nullopt when it can.
// An object's empty name is its default one again; a layer needs a name.
std::optional<std::string> NameProblem(Kind kind, const std::string& name);

// The longest name taken, in bytes.
inline constexpr std::size_t kMaxName = 1000;

// Power Rename: many rows' new names, given together and made one undo step.
struct RenameItem {
    int id = 0;
    std::string name;
};

// The most rows one Power Rename may name.
inline constexpr std::size_t kMaxRenames = 20000;

// items as the panel sends them, [{"id", "name"}, ...], into out, in order;
// why not, when it is not that or names a row twice. Each name is checked
// with NameProblem once its row's kind is known.
std::optional<std::string> ReadRenames(const Json& items, std::vector<RenameItem>& out);

// The Illustrator commands the panel runs for keys its page keeps: the
// panel is a web page, and Chromium takes Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A
// (Cmd on macOS) for its own editing, so pressed in the panel they never
// reached Illustrator. The page sends them here by command name ("copy",
// "cut", "paste", "selectall"), and only these run.
bool IsPanelCommand(const std::string& name);

} // namespace ipt::layers_panel
