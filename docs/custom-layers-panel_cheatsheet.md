# Custom Layers Panel Cheatsheet

The most needed first. The [full guide](custom-layers-panel.md) explains each
item.

## Settings and Defaults

| Setting | Default | Range or choices |
| --- | --- | --- |
| Row height | 24 px | 16 to 48 px |
| Room after the last row | 120 px | 0 to 1000 px |
| Mark the end of the list | On | On, Off |
| Indent per level | 16 px | 8 to 32 px |
| Show objects, not only layers | On | On, Off |
| Show layers PowerToys adds | Off | On, Off |
| Follow and change the selection | On | On, Off |
| Scroll speed | 1 x | 0.5 to 5 x |
| Drag-n-Copy Layer Moves Down | Off | On, Off |
| Pathfinder Keeps Top Layer Name | Off | On, Off |
| Group Keeps Top Layer Name | Off | On, Off |
| Rows sent at a time (Advanced) | 500 | 50 to 2000 |

| In the panel | Means |
| --- | --- |
| Arrow | Opens or closes the row |
| Color bar | The layer's color |
| Eye, crossed eye | Visible, hidden |
| Lock | Locked |
| Italics | A non-printing layer |
| Dimmed italics | A template layer |
| Underline | A clipping path |
| Show more | The next 500 rows of a large layer |
| Faint eye or lock | Hidden or locked by the layer or group it is in |
| Tinted row, square at the right | Selected |
| Small square at the right | Holds something selected |
| Triangle at the right edge | The current layer |
| Line or box while dragging | Where the rows will go; red when refused |

| To | Do this |
| --- | --- |
| Hide or show | Click the eye |
| Lock or unlock | Click beside the eye |
| Hide all the others, or show all | Alt-click the eye (Option-click on macOS) |
| Lock all the others, or unlock all | Alt-click the lock (Option-click on macOS) |
| Rename | Double-click the name; Enter saves, Esc does not |
| Take it back | Edit > Undo: one step each |
| Select | Click the row; a layer's row selects all on it |
| Add or take away | Ctrl-click (Cmd-click on macOS) |
| Select a range | Shift-click; Ctrl-Shift-click adds it |
| Move above or below a row | Drag to its upper or lower edge |
| Move into a layer or group | Drag to the middle of its row |
| Move several | Select them, drag one |
| Stop a drag | Esc |
| Copy, cut, paste, select all | Ctrl+C, X, V, A (Cmd on macOS) with the panel in front |
| Rename many at once | Panel menu > Power Rename… |
| Number rows | Power Rename, Replace with `Part ${}` or `Part ${padding=2}` |
| A copy below its original | Turn on Drag-n-Copy Layer Moves Down, then Alt-drag |
| Keep the top name | Turn on Pathfinder or Group Keeps Top Layer Name |

## Menus

| Menu item | What it does |
| --- | --- |
| Window > PowerToys > Layers (PowerToys) | Opens the panel |
| Window > Extensions > Layers (PowerToys) | Opens it too |
| Panel menu > Power Rename… | Renames many rows at once, with a preview |
| Panel menu > Drag-n-Copy Layer Moves Down | On or off: an Alt-drag copy goes below its original |
| Panel menu > Pathfinder Keeps Top Layer Name | On or off: a Pathfinder result takes the top object's name |
| Panel menu > Group Keeps Top Layer Name | On or off: a new group takes the top object's name |
| Panel menu > Panel Settings… | This panel's page in PowerToys Settings |

## Shortcuts

| Shortcut | What it does |
| --- | --- |
| None by default | Give the menu item one in Edit > Keyboard Shortcuts |
| Alt-click (Option-click) | On an eye or a lock: all the other rows beside it |
| Enter, Esc | While renaming: save, or leave the name as it was |
| Ctrl-click (Cmd-click), Shift-click | On a row: add or take away, or a range |
| Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+A (Cmd on macOS) | With the panel in front: Copy, Cut, Paste, Select All |
| Enter, Esc, Tab | In Power Rename: rename, close, next field |

## Files and Folders

| What | Windows | macOS |
| --- | --- | --- |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |
