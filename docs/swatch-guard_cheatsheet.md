# Swatch Guard Cheatsheet

The most needed first. The [full guide](swatch-guard.md) explains each item.

## Settings and Defaults

| Setting | Default | Range or choices |
| --- | --- | --- |
| With a swatch a library item added | Move it into a swatch group | Move it into a swatch group, Remove it |
| Group name | Swatch Guard | Up to 64 characters |
| Gradients | On | On, Off |
| Patterns | On | On, Off |
| Process and global colors | On | On, Off |
| Spot colors | Off | On, Off |
| Never touch swatches named | None | Up to 50 names, `*` for any run of characters |
| Never touch swatches in these groups | None | Up to 50 group names |
| Time after a panel click (Advanced) | 1500 ms | 300 to 5000 ms |

| A new swatch | Kept or cleaned up |
| --- | --- |
| Added by New Swatch, dragging (from a swatch library too), Add Used Colors, Make Pattern, Paste, Recolor Artwork, Color Guide | Kept |
| Added right after a click in the Libraries panel, and painted onto the selection | Cleaned up |
| Added by clicking a gradient or pattern in a swatch library's panel with art selected | Cleaned up |
| Matched by Never touch swatches named, or in a group listed under Never touch swatches in these groups | Kept |
| A spot color, with Spot colors off | Kept |

## Menus

| Menu item | What it does |
| --- | --- |
| Window > PowerToys > Swatch Guard > Clean Now… | Look through the front document's library-named swatches |
| Window > PowerToys > Swatch Guard > Undo Last Cleanup | Bring back the last cleanup in the front document |
| Window > PowerToys > Swatch Guard > Trust Current Swatches | Count everything there now as yours |

## Shortcuts

| Shortcut | What it does |
| --- | --- |
| None by default | Assign one in **Edit > Keyboard Shortcuts** |
| Edit > Undo, right after a library apply | Takes back the apply and the cleanup together |

## Files and Folders

| What | Windows | macOS |
| --- | --- | --- |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Recent cleanups | `%APPDATA%\illustrator-powertoys\state.json` | `~/Library/Application Support/illustrator-powertoys/state.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |
