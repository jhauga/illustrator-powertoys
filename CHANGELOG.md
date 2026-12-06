# Changelog

> Release mode: released - versions, tags and GitHub Releases apply.

All notable changes to this project are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
the scheme in [README.md › Versioning](README.md#versioning).

## [1.0.0-alpha.0.1.0] - 2026-12-06

### Added

- Custom Layers Panel: a menu behind the button at the panel's top right,
  with Power Rename, three switches and Panel Settings.
- Custom Layers Panel: Power Rename renames many rows at once. Find, as
  text or a regular expression, and Replace with; `${}` numbers the rows,
  with a start, an increment and padding; five letter cases; the selected
  rows or all rows shown, layers, objects or both. The preview shows each
  new name as you type, a layer that would be left with no name keeps its
  own, and every name changes in one undo step, PowerToys: Power Rename.
- Custom Layers Panel: Drag-n-Copy Layer Moves Down, off at first. An
  Alt-drag (Option-drag) copy on the canvas goes right below its original
  instead of above it, in the same undo step as the drag.
- Custom Layers Panel: Pathfinder Keeps Top Layer Name and Group Keeps Top
  Layer Name, off at first. A Pathfinder result or a new group takes the
  name of the top object it was made from, or of the first one below it
  with a name, instead of `<Path>`, `<Compound Path>` or `<Group>`, in the
  same undo step. Each switch is also a setting in PowerToys Settings.
- Core: `core.focusPage` gives an HTML panel's page the keyboard on
  Windows, for a docked panel, which keeps none after a choice from its
  menu.

### Fixed

- Custom Layers Panel: after a layer's row selected everything on it, its
  sublayers stayed marked as holding a selection.
- Custom Layers Panel: Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A did nothing while
  the panel had the focus.

## [1.0.0-alpha.0.0.1] - 2026-11-29

### Added

- Packaging: install scripts in the zips. On Windows, `install.cmd` copies
  the plug-in into every Illustrator 2026 and 2027 it finds, or the ones
  named with `-Version`, asking for administrator permission once for the
  `Plug-ins` folder, and the CEP extension into the person's own folder;
  `uninstall.cmd` removes both and asks about settings and logs. On macOS,
  `install.sh` does the same, clearing the quarantine flag first. Each
  stops while Illustrator runs, or when the setup program or the package
  installed PowerToys.

### Changed

- Illustrator 2027 (31.x) is named as tried and working in the docs, the
  zips' `INSTALL.txt`, the Windows setup program and the macOS package.
  2026 stays the version every check runs on, and Scroll Boost and Swatch
  Guard still ask for an OK before they start on 2027.

### Fixed

- Swatch Guard: a gradient or pattern from a swatch library's panel
  (Window > Swatch Libraries, or Other Library), clicked with art selected,
  now moves into the Swatch Guard group or is removed, as a CC Library's
  does; before, its swatch stayed in the Swatches panel. A click in a
  native panel counts only while a swatch library open in a panel holds a
  swatch of the same name and kind, so swatches made in the Swatches panel,
  and one dragged in from a swatch library, stay. `core.suiteCheck` covers
  the swatch libraries suite it takes, handed over in 30.8.2 and 31.0.0.

## [1.0.0-alpha.0.0.0] - 2026-11-29

### Added

- Repository: one version source in `VERSION` with `tools/version.mjs` to
  check, derive and bump it.
- Core: the module system. Modules register themselves, declare their
  settings in `module.json`, and get menus, notifiers, idle-time tasks,
  document edits, per-document state and bridge methods from the core.
  Settings are per-user JSON, validated, written whole and atomically, with
  migrations and unknown keys kept. Daily logs; safe mode after a start that
  did not settle; modules that fail repeatedly are switched off for the
  session.
- PowerToys Settings: a window opened from Edit > Preferences > PowerToys
  Settings… (Illustrator > Settings on macOS) and Window > PowerToys >
  Settings…, listing every module with its state and switch. Each module's
  page is a form built from its settings, with switches, sliders, choices,
  text, lists, a folder chooser, key capture and colors; changes apply as
  they are made, and a refused value shows the reason under its field.
  Reset to defaults, Open docs, a Welcome page listing every module, an
  About page, ways back from safe mode, from errors and from the version
  check, and light and dark themes that follow Illustrator.
- Core: deferred document edits get an undo step of their own, joined to
  the step before, or kept out of undo, as each asks. Layers a module adds
  for itself are tagged and removed from a file that opens while that
  module is off. Folder settings are stored as full paths, and an
  oversized bridge request is refused with a reason.
- Color Copy: Edit > Copy Color copies the selection's fill or stroke as
  HEX, RGB, CMYK, HSL or a CSS custom property named after its swatch,
  with Copy Fill As and Copy Stroke As submenus for each format. Values
  come from Illustrator's own color conversion with the document's
  profiles; global and spot colors give their tint, gradients their stops,
  and several objects a list in stacking order, each color once.
- Snapshot Saver: timestamped copies of changed documents in a folder of
  their own, on an interval and after a pause in editing, written as Save a
  Copy writes, kept out of Recent Files, and pruned to a number per
  document. The document keeps its name, path, unsaved state and undo
  history. Window > PowerToys > Snapshots has Snapshot Now and shows the
  folders. Off by default.
- Layers Bottom Cue: an end marker layer kept under the last layer (hidden,
  locked, never current, found by a tag rather than its name, adopted as an
  ordinary layer if art lands in it) or a highlight color on the bottom
  layer that moves with it. Repairs join the person's own undo step and wait
  out their Undo and Redo; the marker and the color are left out of files
  written by Save As, Save a Copy, scripts and snapshots. Off by default.
- Scroll Boost: faster wheel and trackpad scrolling inside Illustrator only,
  while chosen keys are held or when scrolling fast, over panels and lists
  or everywhere, keeping small movements smooth. Never in menus or dialogs,
  and system mouse settings are untouched. Off by default.
- Core: one input service for modules, a single hook installed only while
  a module on asks for it, which tells the document, panels, dialogs,
  menus and HTML panels apart by rules kept as data, with a General setting
  that removes it.
- Swatch Guard: swatches a CC Library gradient, pattern or color adds as a
  side effect move into a swatch group of their own, or are removed, while
  everything added on purpose stays. Art keeps its paint, one Undo takes
  back the library apply and the cleanup together, and Undo Last Cleanup
  brings a cleanup back. Clean Now looks through swatches from before,
  with each one confirmed first. Off by default.
- PowerToys Settings: a module can add a part of its own below its
  settings, and its menu items can open the window on its page.
- Command Palette: Ctrl+Alt+Shift+Q opens a search box that finds and runs
  any of Illustrator's menu commands, and the menu items plug-ins add, by
  part of its name or its initials, with recently used commands first. It
  opens once and comes back at once after that. On by default.
- Custom Layers Panel, first version: a Layers panel of PowerToys' own,
  with its own row height, room after the last row, an end mark and a
  scroll speed. It lists layers and objects with their colors, kinds and
  states, opens large layers 500 rows at a time, draws only the rows in
  view, and follows every change to the document. Its eye and lock columns
  hide, show, lock and unlock, with Alt-click (Option-click) for all the
  others, and a double-click renames; each is one undo step, named for
  what it did. A click selects a row's objects, with Ctrl-click and
  Shift-click for more, and what is selected on the canvas is marked, with
  the layers and groups holding it. Rows drag above, below or into others,
  the selected ones together, with the native panel's refusals and one undo
  step for each drop. On by default.
- Build: CMake presets for Windows and macOS and a `logic-only` preset that
  needs no SDK; a development install script and an integration test runner
  that starts its own Illustrator, with scenarios for every module and the
  performance budgets; manual checklists for what a person must see, and a
  short re-test after each Illustrator update; and a spike build whose
  probes measure the design questions modules depend on. The spike build
  never ships.
- Packaging: a Windows zip with `INSTALL.txt`, holding the plug-in and the
  CEP extension, signed (self-signed in alpha), and workflows that test
  everything the SDK is not needed for and draft a release from a tag. The
  scripts for a Windows setup program and a macOS package, zip and
  `uninstall.sh` are written; those files are not in this release.
- Documentation: a site published to GitHub Pages, with a grouped side
  menu, light and dark themes, and a guide, quickstart and cheatsheet for
  every module, with screenshots and diagrams; a quickstart and cheatsheet
  for the whole project; and checks that keep the module tables, the
  site's copies and every link current. The PowerToys mark, with icons for
  the Windows setup program and for the Custom Layers Panel in Illustrator's
  docks.

[1.0.0-alpha.0.1.0]: https://github.com/jhauga/illustrator-powertoys/releases/tag/v1.0.0-alpha.0.1.0
[1.0.0-alpha.0.0.1]: https://github.com/jhauga/illustrator-powertoys/releases/tag/v1.0.0-alpha.0.0.1
[1.0.0-alpha.0.0.0]: https://github.com/jhauga/illustrator-powertoys/releases/tag/v1.0.0-alpha.0.0.0
