# Snapshot Saver Cheatsheet

The most needed first. The [full guide](snapshot-saver.md) explains each
item.

## Settings and Defaults

| Setting | Default | Range or choices |
| --- | --- | --- |
| Every | 10 minutes | 1 to 240 minutes |
| Keep per document | 20 | 1 to 500 |
| Snapshot folder | `{documents}/Illustrator PowerToys/Snapshots` | Any folder |
| Snapshot documents never saved | On | On, Off |
| Wait for a pause of | 5 seconds | 0 to 60 seconds |
| Skip documents larger than (Advanced) | 500 MB | 0 (no limit) to 100,000 MB |
| Keep free on the disk (Advanced) | 1024 MB | 0 to 1,000,000 MB |

## Menus

| Menu item | What it does |
| --- | --- |
| Window > PowerToys > Snapshots > Snapshot Now | A snapshot of the front document, now |
| Window > PowerToys > Snapshots > Open Snapshot Folder | Shows the folder |
| Window > PowerToys > Snapshots > Open This Document's Snapshots | Shows this document's snapshots |

## Shortcuts

| Shortcut | What it does |
| --- | --- |
| None by default | Assign one in **Edit > Keyboard Shortcuts** |

## Files and Folders

| What | Windows | macOS |
| --- | --- | --- |
| Snapshots | `%USERPROFILE%\Documents\Illustrator PowerToys\Snapshots\<name>--<key>\` | `~/Documents/Illustrator PowerToys/Snapshots/<name>--<key>/` |
| One snapshot | `Logo--2026-11-28_14-05-33.ai` | the same |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |
