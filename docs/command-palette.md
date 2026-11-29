# Command Palette

Illustrator has hundreds of menu commands, and finding one means knowing
which menu, and which submenu, it lives in. The Command Palette is a search
box: press a shortcut, type part of a command's name, press Enter, and the
command runs. Also as a [quickstart](command-palette_quickstart.md) and a
[cheatsheet](command-palette_cheatsheet.md).

![The Command Palette with "outline" typed: Outline Stroke and other commands, each with its menu](assets/screens/command-palette.png)

## What It Does

In `Untitled-1.ai`, press **Ctrl+Alt+Shift+Q** (on macOS,
**Command+Option+Shift+Q**). A box opens near the top of Illustrator's
window. Type `outline str` and **Outline Stroke** comes first; press
**Enter** and it runs on the selection, as if you had chosen
**Object > Path > Outline Stroke**. The palette closes as the command runs.

Initials work too: `nl` finds **New Layer**. With the box empty, the
palette lists the commands you used last, newest first.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Command Palette** in the list.
3. Switch it on.

The Command Palette starts on: it changes nothing until you run a command
with it.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Shortcut | Ctrl+Alt+Shift+Q | A letter or digit with Ctrl (Command on macOS), optional Shift and Alt | The default key for the menu item, from the next start |
| Results shown | 12 | 5 to 30 | How many commands the list shows |
| Recent commands kept | 8 | 0 to 30 | Listed, newest first, while the box is empty; 0 keeps none |
| Include commands from plug-ins | On | On, Off | Menu items other plug-ins add, PowerToys' own among them |
| Show each command's shortcut | On | On, Off | The key next to each command, where Illustrator has one |

## How It Works

The list holds Illustrator's own menu commands, each with its menu path,
and the menu items plug-ins add. The words come from Illustrator itself, in
the language it runs in where it says them, and the shortcuts are the ones
in its menus.

Search matches the letters you type in order, anywhere in a command's name,
and ranks the closest first: the start of a word, letters in a row and the
start of the name count most, and the menu path counts too, at a lower
weight, so `view rulers` finds **Show Rulers** under **View > Rulers**.
Commands you used lately come first among close matches.

The palette opens the first time you press the shortcut, which takes about
a second, and stays loaded after that, so it comes back at once.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Window > PowerToys > Command Palette | Ctrl+Alt+Shift+Q | Opens the palette |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**, under
Menu Commands, the palette's own too.

| In the palette | What it does |
| --- | --- |
| Typing | Finds commands |
| Up, Down, Page Up, Page Down | Moves the selection |
| Enter, or a click | Runs the selected command |
| Esc, or a click outside | Closes the palette |

## Edge Cases and Limits

- Every command is listed whether or not it can run right now: Illustrator
  does not tell whether a menu command is available until its menu opens.
  A command that cannot run does nothing, or Illustrator says why.
- When Illustrator refuses a command, the palette says so the next time it
  opens.
- Commands that open a dialog open it as usual.
- A toggle such as **Show Rulers** keeps the name its menu showed last.
- A few commands run through Illustrator's scripting instead (image
  tracing modes, Live Paint and some text commands), which works the same
  for you.
- The list does not hold actions or scripts.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| The shortcut does nothing | The module is off, or another command has the key | Switch it on; check Edit > Keyboard Shortcuts |
| A command is missing | It comes from a plug-in and Include commands from plug-ins is off | Switch that setting on |
| The palette comes up slowly | It is the first time since Illustrator started | It is quick after that |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

On macOS the default shortcut is **Command+Option+Shift+Q**. Showing and
hiding the palette on macOS is written but has not been tried on a Mac yet.
