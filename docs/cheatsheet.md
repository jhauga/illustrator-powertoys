# Illustrator PowerToys Cheatsheet

<!-- Written by tools/gen-docs.mjs from CHEATSHEET.md: edit that file. -->

Every module's menus and shortcuts on one page, and where PowerToys keeps
its files. Each module's own cheatsheet lists its settings and defaults.

## Modules

| Module | Starts | Where it is | Cheatsheet |
| --- | --- | --- | --- |
| PowerToys Settings | Always | Edit > Preferences > PowerToys Settings… | [Settings](powertoys-settings_cheatsheet.md) |
| Color Copy | On | Edit > Copy Color | [Color Copy](color-copy_cheatsheet.md) |
| Command Palette | On | Ctrl+Alt+Shift+Q | [Command Palette](command-palette_cheatsheet.md) |
| Custom Layers Panel | On | Window > PowerToys > Layers (PowerToys) | [Custom Layers Panel](custom-layers-panel_cheatsheet.md) |
| Layers Bottom Cue | Off | In the Layers panel, once it is on | [Layers Bottom Cue](layers-bottom-cue_cheatsheet.md) |
| Scroll Boost | Off | Hold Ctrl while scrolling, once it is on | [Scroll Boost](scroll-boost_cheatsheet.md) |
| Snapshot Saver | Off | Window > PowerToys > Snapshots | [Snapshot Saver](snapshot-saver_cheatsheet.md) |
| Swatch Guard | Off | Window > PowerToys > Swatch Guard | [Swatch Guard](swatch-guard_cheatsheet.md) |

On macOS, Edit > Preferences is Illustrator > Settings, Ctrl is Command and
Alt is Option, except in Scroll Boost's keys, which are Control.

## Menus

| Menu item | What it does |
| --- | --- |
| Edit > Preferences > PowerToys Settings… | Opens PowerToys Settings |
| Window > PowerToys > Settings… | Opens PowerToys Settings too |
| Edit > Copy Color > Copy Fill, Copy Stroke | The selection's fill or stroke, in the chosen format |
| Edit > Copy Color > Copy Fill As, Copy Stroke As | HEX, RGB, CMYK, HSL or CSS, this time |
| Window > PowerToys > Command Palette | Opens the palette |
| Window > PowerToys > Layers (PowerToys) | Opens the Custom Layers Panel |
| The Custom Layers Panel's menu > Power Rename… | Renames many rows at once |
| Window > PowerToys > Snapshots > Snapshot Now | A snapshot of the front document, now |
| Window > PowerToys > Snapshots > Open Snapshot Folder | Shows the snapshot folder |
| Window > PowerToys > Snapshots > Open This Document's Snapshots | Shows this document's snapshots |
| Window > PowerToys > Swatch Guard > Clean Now… | Looks through the front document's library-named swatches |
| Window > PowerToys > Swatch Guard > Undo Last Cleanup | Brings back the last cleanup |
| Window > PowerToys > Swatch Guard > Trust Current Swatches | Counts every swatch there now as yours |

## Shortcuts

| Shortcut | Where | What it does |
| --- | --- | --- |
| Ctrl+Alt+Shift+Q | Anywhere | Opens the Command Palette |
| Up, Down, Enter, Esc | Command Palette | Choose, run, close |
| Hold Ctrl while scrolling | Panels and lists | Scrolls twice as far (Scroll Boost) |
| Alt-click an eye or a lock | Custom Layers Panel | All the other rows beside it |
| Double-click a name | Custom Layers Panel | Renames it: Enter saves, Esc leaves it |
| Ctrl-click, Shift-click | Custom Layers Panel | Adds to the selection, or selects a range |
| Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+A | Custom Layers Panel | Copy, Cut, Paste, Select All, as on the canvas |
| Edit > Undo after a library apply | Swatch Guard | Takes back the apply and its cleanup together |

Every menu item can take a key of your own in **Edit > Keyboard
Shortcuts**, under Menu Commands.

## Files and Folders

| What | Windows | macOS |
| --- | --- | --- |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Recent commands, cleanups | `%APPDATA%\illustrator-powertoys\state.json` | `~/Library/Application Support/illustrator-powertoys/state.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |
| Snapshots, at first | `Documents\Illustrator PowerToys\Snapshots\` | `~/Documents/Illustrator PowerToys/Snapshots/` |
| The plug-in | `<Illustrator>\Plug-ins\illustrator-powertoys\` | `<Illustrator>/Plug-ins/illustrator-powertoys/` |

## Safe Mode

Every module starts switched off after a start that crashed, or when a
file named `safe-mode` is in the settings folder, or with the environment
variable `IPT_SAFE_MODE=1`. PowerToys Settings shows a banner, and
**Enable modules again** ends it.
