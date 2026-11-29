# Spike Probes

Experiments that answer the design questions spikes S1 to S6 ask, before
modules rely on the answers. The module builds only with `IPT_SPIKES=ON`
(the `win-x64-spikes` and `mac-universal-spikes` presets) and never ships.

| Path | Holds |
| --- | --- |
| `module.json` | The manifest; its two windows time how fast a palette window opens |
| `native/SpikeProbesModule.cpp` | The probes: menus under Window › PowerToys › Spikes, bridge methods for the drivers, notifier logging |
| `native/InputProbe*.{h,cpp,mm}` | S1: the window under each wheel event and pointer press (a message hook on Windows, a local event monitor on macOS); for S2, the modifier keys held when a shortcut probe runs |
| `drivers/` | The scripted runs, from PowerShell through COM |
| `../../ui/spikes/` | The probe pages: the palette window (S2) and the bridge bench (S3) |

The pages live in the repository's `ui/` folder rather than in this module,
because the development link maps only that folder into CEP.

## Logs

Each probe writes JSON lines to `<logs>/spikes/<spike>-<day>.jsonl`, where
`<logs>` is `%LOCALAPPDATA%\illustrator-powertoys\logs` on Windows and
`~/Library/Logs/illustrator-powertoys` on macOS. The drivers write their
results under `build/spikes/`.

## Building and Installing

```powershell
cmake --preset win-x64-spikes
cmake --build --preset win-x64-spikes-release
.\tools\dev-install.ps1 -Preset win-x64-spikes -Spikes
```

`-Spikes` adds the probe windows to the CEP manifest.

## Drivers

Each driver starts an Illustrator of its own and stops if one is already
running. It copies Illustrator's settings folder first and puts it back
afterwards, since the runs toggle panels, change view settings and open
files that would otherwise show in Recent Files. The copies it replaced are
kept under `build/spikes/host-settings-<spike>-after/`.

| Driver | Spike | What it does |
| --- | --- | --- |
| `S2-sweep.ps1` | S2 | Dumps the menus; runs each catalog command three ways with a watchdog that pictures and closes any dialog; times the palette window |
| `S2-catalog.mjs` | S2 | Builds the draft command catalog from the SDK's `AIMenuCommandString.h` into `build/` (the header is Adobe's) |
| `S2-shortcuts.mjs` | S2 | Checks candidate default shortcuts against Illustrator's default set and the system's |
| `S2-hide.ps1` | S2 | Keeps the modeless palette window loaded, hides and shows it by handle, and times the first frame after each show through its debugging port |
| `S3-bench.ps1`, `S3-bench.mjs` | S3 | Round trips over CSXS events and script messages, in the settings window through its debugging port |
| `S4-removal.ps1` | S4 | Removes swatches that are in use, on copies, and compares pictures of the art before, after, and after saving and reopening |
| `S5-write.ps1`, `S5-images.mjs` | S5 | Writes copies of fixture documents three ways (`write`, `saveCopy`, and `batch` with the batch export flag) and checks the document, its undo history, its links and Recent Files; `-RecentOnly` runs only the Recent Files check |
| `S6-edits.ps1` | S6 | Edits in the write notifiers for each save kind (`menuSave` runs the native Save command), each undo kind, the notifier sequence around undo (`-MenuUndoOnly` for the native Undo and Redo commands), and a stress run (`-KeepHow move` keeps the marker last by moving its layer group) |
| `collect-logs.mjs` | All | Copies the logs and results into `.claude/spikes/logs/`, with the user folder, user name, computer name and email addresses replaced, and file and workspace names in the menu dump blanked |
| `desk/desk.ps1`, `desk/Desk.cs` | Sittings | Drives a sitting through the desktop: screenshots with a coordinate grid, mouse and keyboard input sent only to an Illustrator brought to the front, and popup menus read by item text |

The parts that need a person (S1 scrolling, S4 library actions, the S2
shortcut checks, cloud documents) are in `.claude/spikes/SITTING.md`. A
person can do them by hand, or drive them with `desk/desk.ps1`. Injected
input reaches native panels and dialogs as a mouse does, but not drags out
of the Libraries panel: it holds the drag until the next click.
