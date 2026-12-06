# illustrator-powertoys TODO

The queue for illustrator-powertoys, a resident, modular plugin for Adobe
Illustrator 2026, taken in the order set in `.claude/current.roadmap.md`. The
design an item refers to is in the module's page in `docs/`,
`docs/module-authoring.md` or the spike reports in `.claude/spikes/`, and
D1 to D18 are the decisions listed in the roadmap.

## Current

- [ ] `custom-layers-panel-edits` failed in two of three full runs on the
      build with the sitting's fixes
  - **Issue**: after its first step the Art layer's objects were not
    listed, so "hide an object" found no row, and the scenario's Undo then
    took back its own setup, failing every check after it. It passed alone,
    in three shorter runs and in the third full run.
  - **Goal**: ten full runs in a row without it, or the cause found. The
    scenario now checks that the layer opens and lists the rows when a
    check fails.
  - *Found 11-29-26*: the same first step failed in
    `custom-layers-panel-move` in P20's first full run. A document made
    while the panel shows none is loaded twice, once by the panel on the
    document change and once on the core's reset (three loads in all by
    the first open, the panel's new `loads` count says), and a load closes
    every row, so a click on the arrow between the two is lost. The four
    panel scenarios now open a row with `openRow`
    (`tools/integration/lib/ui.mjs`), which clicks again if a load closed
    it and waits for the panel to be quiet; the next two runs needed one
    click each. Left: one load instead of two, so a person's click is not
    lost either.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [ ] The Windows setup program compiled and tested: it installs into
      30.8.2, the plug-in loads, and the uninstaller removes everything
  - *Waiting 11-29-26*: Inno Setup 6 is not installed, and setup and its
    uninstaller each need an administrator's yes at the UAC prompt (D18).
    `node tools/package.mjs` builds it once ISCC is found.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [ ] Command Palette: leave out Illustrator's placeholder items, and put
      commands before swatch libraries of the same name
  - **Issue**: at the sitting, `nl` listed three "No Libraries found"
    items (Window > Brush, Graphic Style and Symbol Libraries) before New
    Layer, and `print` listed the Print swatch library before File >
    Print….
  - **Goal**: placeholders are not listed; a command outranks a library
    with the same name.
  - From: Alpha Hardening
- [ ] Menu shortcut key boxes take keys a menu shortcut cannot have
  - **Issue**: a `keyCombo` with `requireKey` takes F-keys, Space, arrows
    and the other named keys, but a default menu shortcut needs a letter or
    digit; `MenuHost` refuses the rest and says so only in the log.
  - **Goal**: the key box refuses them with the reason under the field (a
    schema flag such as `menuKey`), for Color Copy's and the Command
    Palette's shortcuts.
  - From: Alpha Hardening

### User Use Only - `TODO` Items for User

- [ ] Decide whether a Mac is available for the macOS checks (D11)
- [ ] Swatch Guard's library rows (3, 4, 5, 16 and the library half of 18):
      answer D17 in the decisions file; nothing waits on it
- [ ] Install Inno Setup 6 (needed by P18's setup program; D18)
- [ ] Make `Plug-ins\illustrator-powertoys` in Illustrator 2026 writable for
      your account again: P18's zip test removed the folder, as its
      Uninstall steps say, and the development install needs it. From an
      elevated PowerShell:

  ```powershell
  $dir = "C:\Program Files\Adobe\Adobe Illustrator 2026\Plug-ins\illustrator-powertoys"
  New-Item -ItemType Directory -Force $dir
  icacls $dir /grant "${env:USERNAME}:(OI)(CI)M"
  ```

- [ ] A ZXP signing certificate; a self-signed one is fine for alpha (needed
      by P18)
- [ ] Name the copyright holder in `LICENSE`, if it should be a person or an
      organization rather than "illustrator-powertoys contributors"
- [ ] Make Illustrator 2027's plug-in folder writable for your account
      (needed by `tools/dev-install.ps1 -Version 2027`; the zip's
      `install.cmd` asks for administrator permission instead), from an
      elevated PowerShell:

  ```powershell
  $dir = "C:\Program Files\Adobe\Adobe Illustrator 2027\Plug-ins\illustrator-powertoys"
  New-Item -ItemType Directory -Force $dir
  icacls $dir /grant "${env:USERNAME}:(OI)(CI)M"
  ```

- [ ] Apple Developer Program membership, then Developer ID Application and
      Developer ID Installer certificates and a `notarytool` keychain
      profile (by beta)
- [ ] A Windows code signing certificate or Azure Trusted Signing (by beta)

## Initial Commit: Core and Settings

The module system and everything a module must not duplicate: the build,
SDK access, menus, notifiers, settings, logging, deferred work, the document
edit wrapper, the bridge, and the settings window opened from Illustrator's
Preferences menu. Phases P0 to P3 and P6. Work here ships in
`1.0.0-alpha.0.0.0` and moves no version before the initial commit.

Next version: minor.

## Initial Commit: Spikes

Short experiments that answer one question each before a design is
committed to: the SDK inventory (S0, in P1), the window under the pointer
(S1), menu commands (S2), the bridge (S3), swatch origin (S4), writing a
copy (S5) and edits from notifiers (S6). Each has a pass bar and a
fallback, so no module waits on an answer being yes. Phases P4 and P5.

Next version: patch.

## Initial Commit: Color Copy

Copying the fill or stroke color of the selection to the clipboard as HEX,
RGB, CMYK, HSL or CSS, converted with the document's color profiles. Phase
P7. On by default (D4).

Next version: minor.

## Initial Commit: Snapshot Saver

Timestamped backup copies of open, modified documents on an interval,
written without changing the original file, its path or its saved state.
Phase P8. Off by default (D4).

Next version: minor.

## Initial Commit: Layers Bottom Cue

Making the bottom of the native Layers panel obvious, with an end marker
layer or a highlight color on the bottom layer, kept out of saved files.
Phase P9. Off by default (D4).

Next version: minor.

## Initial Commit: Scroll Boost

Faster mouse wheel and trackpad scrolling inside Illustrator only, through
the core's single input service, never changing system mouse settings. It
relies on unofficial in-process event handling, so it is gated by host
version and re-tested after every Illustrator update. Phase P10. Off by
default (D4).

Next version: minor.

## Initial Commit: Swatch Guard

Removing swatches that applying a Creative Cloud Library item adds as a side
effect, without ever removing a swatch the person made on purpose. Phase
P11. Off by default (D4).

Next version: minor.

## Initial Commit: Command Palette

A keyboard-launched search box that finds and runs any Illustrator menu
command by name, recently used commands first. Phase P12. On by default
(D4).

Next version: minor.

## Initial Commit: Custom Layers Panel

A replacement Layers panel in CEP, dockable like a native panel, with the
C++ module owning the data and the panel only rendering and sending
intents. Built in four phases, P13 to P16, each with its own budgets. On by
default (D4).

Next version: minor.

### Phase A: Read-Only Tree (P13)

### Phase B: Toggles and Rename (P14)

### Phase C: Selection Sync (P15)

### Phase D: Drag to Reorder (P16)

## Initial Commit: Testing, Packaging and Docs

Everything between eight working modules and a published initial commit:
the full integration and performance runs and the owner's test sitting, the
installers and release tooling, the documentation site, the initial commit
itself, and publishing. Phases P17 to P21.

Next version: patch.

### P17: Integration, Performance and the Test Sitting

### P18: Packaging and Release Tooling

### P19: Documentation Site

### P20: Final Assembly and the Initial Commit

### P21: Publish

## Alpha Hardening

Milestone M1, `1.0.0-alpha.0.x.y`: macOS verified, every manual checklist
passed on both systems, the performance targets met, and a week of the
owner's daily use with no crash. Also the follow-ups found while planning
that do not add a feature. Fixes and checks only.

Next version: patch.

- [ ] The macOS verification sitting (D11): build on a Mac, run every macOS
      check, and add macOS results to every manual checklist
- [ ] Every manual checklist passed on Windows and macOS
- [ ] The performance budgets in `docs/module-authoring.md` met on both
      systems
- [ ] A week of the owner's daily use with no crash
- [ ] Windows 10 x64 checked with Illustrator 30.x, for the compatibility
      matrix
- [ ] After each Illustrator update: the S1 probe and the S2 sweep re-run,
      `window-classes.json` and `menu-commands.json` updated, and the
      performance budgets re-measured
- [ ] An accessibility pass on all CEP UI: keyboard paths, focus, contrast,
      and screen reader labels
- [ ] Illustrator 2027 (31.x): the support decision from the load checks,
      and builds per host version if the 30.x build does not load (D12)
  - *Found 11-29-26*: the 30.x build loads and works in 31.x, by the
    owner's try, and the docs and installers name 2027 as tried.
    `1.0.0-alpha.0.0.1` passed `core.suiteCheck` in 31.0.0, all 29 suites.
    Left: the re-test after an Illustrator update for Scroll Boost and
    Swatch Guard, then `31.x` in their `testedHosts`.
- [ ] Windows on ARM64: check whether Illustrator and the SDK support it
- [ ] The macOS package and zip built and tested on a Mac:
      `node tools/package.mjs` there, then the package's install and
      `uninstall.sh`, and a zip install by its `INSTALL.txt` (D11)
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [ ] The Command Palette's default shortcut on macOS
  - **Issue**: its default is `["Ctrl", "Alt", "Shift", "Q"]`, and on macOS
    `ToItemCmd` (`core/host/MenuHost.cpp`) wants `Cmd` and takes `Ctrl` for
    Control, so it refuses the default and the menu item has no key. The
    docs and every menu shortcut's help say Ctrl is Command on macOS.
  - **Goal**: on macOS a menu shortcut without `Cmd` takes `Ctrl` for
    Command, so Command+Option+Shift+Q works; checked on a Mac (D11).
  - From: Initial Commit: Testing, Packaging and Docs `->` P19:
    Documentation Site
- [ ] The manual rows the P17 sitting could not run: Swatch Guard 3, 4, 5,
      16 and the library half of 18 (a Creative Cloud library, D17),
      Scroll Boost 9 (a touchpad), Custom Layers Panel 36 with another
      language's keyboard
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [ ] The input hook's first wheel event over a window: 136 to 161
      microseconds with Illustrator in front, against the budget's 50
  - **Issue**: finding which window it is (its class chain) waits on system
    calls; every later event over the same window takes 4 to 6
    microseconds, and a burst averages 4.4 to 5.1.
  - **Goal**: under 50 for the first too, or the budget restated as an
    average with the first event's cost recorded.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [ ] Illustrator hung in a script's file open during `layers-bottom-cue`
      in P20's second full run
  - **Issue**: three hangs within two minutes (84 s, 25 s, then one the
    runner ended at 300 s), each with Illustrator's main thread inside
    `InkObj.dll` (Windows Ink) waiting on COM, under a script call;
    no PowerToys code on the stack (`AIHangMonitor.log`, kept in
    `build/p20/`). The same scenario passed in the runs before and after.
    It looks like the `documents.add()` hang met in earlier runs.
  - **Goal**: the cause found, or a way for the runner to avoid it, such as
    leaving pen and touch input off while it runs.
  - From: Initial Commit: Testing, Packaging and Docs `->` P20: Final
    Assembly and the Initial Commit
- [ ] PowerToys Settings: decide whether Esc should close the window
  - **Issue**: CEP closes it on Esc when the focus is on a switch or a
    button rather than in a text box; the page never sees the key.
  - **Goal**: either kept (as a dialog's Esc) and written in the docs, or
    the page asks CEP for Esc as it does for Tab.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting

## Beta: Signing and Installers

Milestone M3, `1.0.0-beta.0.0.0`: signed and notarized installers, tested
upgrades and uninstalls, and the module interface and bridge protocol
frozen at v1. The move to the beta stage itself is set by hand once these
are done.

Next version: patch.

- [ ] Sign the Windows plugin and installer with a certificate or Azure
      Trusted Signing
- [ ] Sign the macOS bundle and package, then notarize and staple the package
- [ ] Wire signing and notarization into `release.yml` once credentials
      exist, read from CI secrets
- [ ] Find out whether the SDK license allows the SDK in CI, and how, so CI
      can build the plugin
- [ ] Upgrade testing: settings migrations across alpha versions, and
      installing over an older build
- [ ] Uninstall leaves nothing behind except the settings the person chose
      to keep
- [ ] Freeze the module interface (`IModule`, `ModuleContext`) and the
      bridge protocol at v1

## Release Candidate

Milestone M4, `1.0.0-rc.0.0.0`, and then the release itself, M5. The move
to the rc stage and the release are set by hand once these are done.

Next version: patch.

- [ ] The compatibility matrix green
- [ ] No open crash or data-loss bug
- [ ] The re-test of unofficial techniques green on the latest 30.x
- [ ] The name and trademark review (D13)
- [ ] Decide whether to list on Adobe Exchange, and what packaging it needs
- [ ] Release `1.0.0`: the tag, the GitHub Release, the site updated, and
      `## Current` refilled for `1.1.0-alpha.0.0.0`

## Beyond the Initial Scope

Additions to the initial modules and the core, kept out of the initial
commit. The ones chosen for `1.0.0` are milestone M2.

Next version: minor.

### Core and Settings Additions

- [ ] A "Collect diagnostics" button that zips the logs and settings for a
      bug report, local only, with no telemetry
- [ ] An opt-in "check for updates" against GitHub Releases, off by default
- [ ] Settings import and export
- [ ] UI string extraction, ahead of any localization

### Custom Layers Panel Additions

- [ ] The target column for appearance targeting
- [ ] Footer buttons: new layer, new sublayer, delete
- [ ] Search and filter
- [ ] A context menu
- [ ] Keyboard navigation, with F2 to rename the row in focus
- [ ] Thumbnails
- [ ] Drag down the eye or lock column to change several rows, as the
      native panel does
- [ ] Ctrl-click (Cmd-click) an eye for that layer's Outline view
- [ ] Open closed layers to show what is selected on the canvas, as the
      native Locate Object does
- [ ] A selection by Direct Selection inside a closed group marks the group;
      open it to the selected path on request
- [ ] Alt-drag (Option-drag) to copy rows, as the native panel does
- [ ] The pointer's left and right position choosing the depth of a drop
      under the last row of an open layer or group

### Command Palette Additions

- [ ] Actions in the palette
- [ ] Scripts from the Scripts folder
- [ ] Localized titles for native commands
- [ ] Enabled state for native commands, if P12 finds `AIMenuSuite`'s
      state stale outside an open menu
- [ ] A native palette window in `core/platform` (Win32 and Cocoa) with the
      search in C++, if the kept-loaded CEP window shows in over 150 ms (S2)

### Swatch Guard Additions

- [ ] Library graphic styles and character styles
- [ ] A library color dragged onto art, and graphic styles, checked by hand:
      S4 could not drag out of the Libraries panel with injected input, and
      the owner's library had no graphic style

### Color Copy Additions

- [ ] Per-character text colors in list mode
- [ ] More formats: OKLCH, SwiftUI and Android
- [ ] Copy as a swatch group

### Snapshot Saver Additions

- [ ] A snapshot browser
- [ ] PDF previews
- [ ] PDF compatibility chosen for copies, through the write call's options
      dictionary (S5: a copy follows the document's last save)
- [ ] A restore command

### Scroll Boost Additions

- [ ] The Layers-only scope, dropped after S1 (every native panel is an
      untitled `OWL.Palette`); back if a way to tell the Layers panel
      apart appears
- [ ] Zoom speed

### Layers Bottom Cue Additions

- [ ] A per-document opt-out, stored in the document dictionary
- [ ] Pausing while scripts run

## Future Modules

New modules, each a folder of its own on the core's services.

Next version: minor.

- [ ] **Artboard Jumper** - fuzzy-search artboards by name or number and
      jump to one
- [ ] **Batch Rename** - rename layers, artboards or objects with patterns,
      numbering, and find and replace
- [ ] **Unused Sweeper** - preview and remove unused swatches, symbols,
      brushes and graphic styles in one pass
- [ ] **Link Doctor** - find missing or modified links and relink a batch
      from one folder
- [ ] **Quick Export** - one-click export of artboards or assets with presets
      saved per document
- [ ] **Repeat Transform** - repeat the last move, rotate or scale a set
      number of times with an offset
- [ ] **Nudge Profiles** - per-document arrow-key increments, cycled with a
      shortcut
- [ ] **Saved Views Plus** - store and recall zoom and scroll positions per
      document with shortcuts
- [ ] **Font Finder** - list the fonts a document uses, jump to each use, and
      replace them in bulk
- [ ] **Image Palette** - build a swatch group from the dominant colors of a
      placed image
- [ ] **Selection Memory** - save named selections and recall them later
- [ ] **Document Stats** - counts of objects, anchor points and embedded
      images, and the heaviest objects
- [ ] **Layer Color Rules** - assign layer colors automatically from naming
      rules
- [ ] **Snapshot Compare** - a visual diff between two snapshots of a
      document
- [ ] **Text Tidy** - change case, fix quotes and trim spaces across selected
      text
- [ ] **Measure Overlay** - show distances between selected objects while a
      key is held
- [ ] **Shortcut Overlay** - hold a key to see the shortcuts for the active
      tool and panel
- [ ] **Zoom Tuning** - set the zoom step and wheel zoom speed, on Scroll
      Boost's input service
- [ ] **Color History** - a strip of recently applied colors, one click to
      reapply
- [ ] **Guide Presets** - create margins, columns and grids from saved
      layouts
- [ ] **Artboards From Selection** - an artboard around each selected
      object, with padding
- [ ] **Pixel Audit** - find objects off the pixel grid or with fractional
      sizes, for screen work
- [ ] **Focus Layer** - dim every layer but the current one with one toggle
- [ ] **Workspace by Document** - switch workspace automatically by the
      document's profile

## Complete

> 202 earlier items in `TODO-archive.md`, newest last.

<details>
<summary>Show Details</summary>

- [x] `README.md` completed
  - *Done 11-29-26*: Getting Started now matches the first release, the
    Windows zip (D18), with the setup program's and macOS's steps kept for
    later; macOS is marked written but not yet built or tested (D11); the
    site's install page and home follow it.
  - From: version.control = null
- [x] `CHANGELOG.md` dated
  - *Done 11-29-26*: `1.0.0-alpha.0.0.0` dated 2026-11-29; the Packaging
    line says the release holds the Windows zip, with the setup program
    and the macOS files written but not in it (D18). The empty
    `## [Unreleased]` heading is drained: `githubtask /t release` takes the
    first heading as the version and stops on "Unreleased".
  - From: version.control = null
- [x] This file archived and `## Current` refilled with up to five items
      from `## Alpha Hardening`; the roadmap rewritten with M0 closed
  - *Done 11-29-26*: the older `## Complete` items rolled to
    `TODO-archive.md` by mcp-todo's archiver; two Windows items joined the
    three still open (the folder's number is 5); the roadmap closes M0,
    orders M1 with the Windows items first while no Mac is known, and
    lists every decision `TODO.md` names, so no reference points outside
    the repository (D14).
  - From: version.control = null
- [x] The validation list in the plan run, every item passing
  - *Done 11-29-26*: VERSION and drift; 153 Catch2 cases (1183
    assertions) and 148 Node tests; the full integration run on 30.8.2,
    26 passed and the 2 opt-in ones skipped, in the third of P20's runs
    (the first lost a click on a layer's arrow to a tree load, now met by
    `openRow`; the second met an Illustrator hang with none of PowerToys'
    code on the stack, an Alpha Hardening item); the budgets met but the
    input hook's first event over a window, an item; every failing manual
    row fixed, the rows not run an item; markdownlint, no dashes, and no
    phase, decision or plan-section talk left in output files; the docs
    current and README opening with Getting Started; nothing tracked that
    is ignored, a secret, an SDK file or build output. The development
    install stayed broken, so the runs loaded the test build from
    `build/plugins` through Illustrator's Additional Plug-ins Folder, the
    owner's settings copied first and put back.
  - From: Initial Commit: Testing, Packaging and Docs `->` P20: Final
    Assembly and the Initial Commit
- [x] `<owner>` filled with `jhauga` wherever it waits
  - *Done 11-29-26*: the two `CHANGELOG.md` links were the last; the site,
    the settings window's links and the setup script already had it.
  - From: version.control = null
- [x] The squashed initial commit on `main`, message `initial commit` with
      the attribution trailer, and no local tag (the release task makes it)
  - *Done 11-29-26*: `main` is an orphan branch with the one commit, the
    tree of `wip`'s last commit; `wip` stays local with its 26 phase
    commits. The release zip in `dist/` was packaged from that tree.
  - From: version.control = null
- [x] The plan file stamped `TASK COMPLETE` at the top and bottom
  - *Done 11-29-26*, before the push, as the owner asked.
  - From: version.control = null
- [x] Push to `jhauga/illustrator-powertoys` with the owner's commands
      (`git branch -M main`, `git remote add origin ...`, `git push -u
      origin main`)
  - *Done 11-29-26*: the repository was empty and the owner's; `main`
    went up with the one `initial commit`. Two fixes followed it, each
    its own commit: the site's home table and CI's test command.
  - From: version.control = null
- [x] Switch Pages on with source GitHub Actions, run `pages.yml`, and
      verify every page and internal link
  - *Done 11-29-26*: on through `gh api` with build type `workflow`; every
    `pages.yml` run passed. `check-site.mjs` on the live site: 50
    addresses answer 200, each module's page among them. The first build
    showed the home page's modules table as text (kramdown reads a table
    right under an HTML comment as part of it); `gen-docs.mjs` now puts an
    empty line around each generated region.
  - From: version.control = null
- [x] The release with `githubtask /t release`, read first; the Windows
      artifacts attached and the changelog section as notes
  - **Done when**: `main` is on GitHub with the one `initial commit`, CI is
    green, the site answers on every page, and the release page holds the
    artifacts.
  - *Done 11-29-26*: once CI was green on every job, the task tagged
    `v1.0.0-alpha.0.0.0` (annotated) on the CI fix, pushed the tag and
    posted the release with this version's `CHANGELOG.md` section as its
    notes; not a pre-release, so `releases/latest` (README's link) finds
    it. The Windows zip was attached with `gh release upload`, and a
    download matched it byte for byte. The task's `make` is WinGet's, on
    the user PATH; a shell that lacks it fails the post.
  - From: version.control = null
- [x] The Illustrator 31.0.0 load check with the full build (D12)
  - *Done 11-29-26*: the owner installed the `1.0.0-alpha.0.0.0` release
    build into Illustrator 2027 by hand, and it loads and works there.
    `core.suiteCheck` there was not reported; it moves to the 2027 support
    item in `## Alpha Hardening`.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] Swatch Guard: swatches a swatch library's panel adds are cleaned up
  - **Issue**: with a shape selected, every click in a swatch library's
    panel (Window > Swatch Libraries) painted the shape and added the
    swatch to the document, and Swatch Guard kept each one: the click was
    in a native panel, which its rule never counted, and S4's row 16 had
    nothing selected (`.support/swatch-guard-init-issue.gif`).
  - **Goal**: those swatches move into the group as a CC Library's do, and
    no swatch added on purpose moves.
  - *Done 11-29-26*: a native panel's click counts while a swatch library
    open in a panel holds a swatch of the new one's name and kind and some
    art is selected, read with `AISwatchLibrariesSuite` only after such a
    click; three new Catch2 cases, S4's report and the module's docs
    updated, rows 20 to 26 added to its checklist.
  - From: Alpha Hardening
- [x] Swatch Guard's swatch library rows checked in Illustrator: rows 20 to
      26 of its manual checklist
  - *Done 11-29-26*: all seven passed in 30.8.2 on the `1.0.0-alpha.0.0.1`
    release build, the agent at the desk: `AISwatchLibrariesSuite` is
    handed over, Dither patterns and a Metallic gradient moved into the
    group 0.3 to 0.4 s after each click, one Undo took back a pattern and
    its move, and the drag, Add to Swatches and Alt-click New Swatch were
    kept. Two findings: an Earthtone color adds no swatch at all (row 22
    and the docs now say so), and a slow drag's reason read
    `notInLibrary`, so the timing is now looked at first (`tooLate`).
  - From: Alpha Hardening
- [x] Install scripts in the zips, for each system
  - *Done 11-29-26*: `install.cmd`, `install.ps1` and `uninstall.cmd` in the
    Windows zip, and `install.sh` beside `uninstall.sh` in the macOS one,
    copied by `tools/package.mjs`; `INSTALL.txt`, README and the install
    page lead with them. `install.ps1` ran against a test copy of the
    folders: the defaults, `-Version` with one, two, an untested and a too
    old year, a `Plug-ins` folder that needs an administrator, a
    development link where the extension goes, and uninstall with and
    without the settings. `install.sh` passed `bash -n` only (D11). The
    `1.0.0-alpha.0.0.1` zip's `install.cmd` then installed into Illustrator
    2026 and 2027 on this machine, asking for administrator permission once
    for 2027, and put a signed copy of the extension where the development
    link was.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [x] Illustrator 2027 named in the docs as tried and working
  - *Done 11-29-26*: README's Getting Started and the install page, the
    site's home, the quickstart, both `INSTALL.txt`, the setup program's
    list of tested versions and the macOS package; 2026 stays the version
    every check runs on, and the docs say Scroll Boost and Swatch Guard
    ask for an OK on 2027.
  - From: version.control = null
- [x] Patch `1.0.0-alpha.0.0.1`
  - *Done 11-29-26*: `node tools/version.mjs bump c`; `CHANGELOG.md` opens
    with its section and the empty `## [Unreleased]` heading is drained.
  - From: version.control = null
- [x] Release `1.0.0-alpha.0.0.1`
  - *Done 11-29-26*: once CI was green on every job, `githubtask /t
    release` tagged `v1.0.0-alpha.0.0.1` (annotated) on `c98ecc1`, pushed
    the tag and posted the release with its `CHANGELOG.md` section, not a
    pre-release, so `releases/latest` finds it; the cleanup kept
    `v1.0.0-alpha.0.0.0`. The Windows zip went up with `gh release upload`,
    and a download matched it byte for byte. `node tools/package.mjs` now
    leaves out an older signature in `ui/` (`META-INF`, `mimetype`), and
    `.gitignore` keeps it and ZXPSignCmd's `.rnd` out of the repository.
  - From: version.control = null
- [x] Custom Layers Panel: selection marks and the edit keys
  - *Done 12-06-26*: a layer's sublayers no longer stay marked as holding
    a selection after its row selected everything on it, and Ctrl+C,
    Ctrl+X, Ctrl+V and Ctrl+A with the panel in front run Illustrator's
    Copy, Cut, Paste and Select All (`edit-keys.js`). Checked with real
    keys in a sitting on 30.8.2 and by `custom-layers-panel-selection`.
  - From: bug inbox
- [x] Custom Layers Panel: the panel's menu, Power Rename and three switches
  - *Done 12-06-26*: the menu behind the panel's top-right button has
    Power Rename (`power-rename.js`, `rename-sheet.js`, one undo step for
    every name), Drag-n-Copy Layer Moves Down, Pathfinder Keeps Top Layer
    Name and Group Keeps Top Layer Name (`Switches.cpp`, `logic/Keep.cpp`),
    each also a setting, and Panel Settings. `core.focusPage` gives the
    docked panel's page the keyboard after a menu choice on Windows.
    Checked with real input in a sitting on 30.8.2, by
    `custom-layers-panel-menu` (39 checks) and the full integration suite;
    checklist rows 69 to 87.
  - From: bug inbox
- [x] Minor `1.0.0-alpha.0.1.0`
  - *Done 12-06-26*: `node tools/version.mjs bump b`; `CHANGELOG.md` opens
    with its section and the empty `## [Unreleased]` heading is drained.
    `githubtask /t release -n` tags and posts it, and the Windows zip goes
    up with `gh release upload`.
  - From: version.control = null

</details>
