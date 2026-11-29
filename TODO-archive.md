# TODO archive

Completed items rolled out of `TODO.md`, oldest first. Nothing reads
this file to decide what to work on: it is here so a finished item can
still be found by name.

## Archived 11-29-26

- [x] `git init`, with a local `wip` branch for the work before the initial
      commit (D3)
  - From: version.control = null
- [x] `VERSION`, the one version source, at `1.0.0-alpha.0.0.0`
  - From: Initial Commit: Core and Settings `->` P0: Scaffold and Planning
    Files
- [x] `tools/version.mjs`: get, check, derive and every bump rule, rolling
      `CHANGELOG.md` on each bump, with tests in `tests/tools/`
  - From: Initial Commit: Core and Settings `->` P0: Scaffold and Planning
    Files
- [x] `.gitignore`, `.gitattributes`, `.editorconfig` and
      `.markdownlint-cli2.jsonc`
  - From: version.control = null
- [x] `LICENSE`, MIT (D1)
  - From: version.control = null
- [x] The `README.md` skeleton, with `## Getting Started` as its first level
      2 heading
  - From: version.control = null
- [x] The `CHANGELOG.md` skeleton, in released mode
  - From: version.control = null
- [x] This file, with an item for every deliverable in P1 to P21
  - From: version.control = null
- [x] `.claude/current.roadmap.md` and `.claude/constants.md`
  - From: version.control = null
- [x] `modules/_template/`, the folder a new module starts from
  - From: Initial Commit: Core and Settings `->` P0: Scaffold and Planning
    Files
- [x] `docs/_templates/`, the three pages a module's docs start from
  - From: version.control = null
- [x] Check the build prerequisites: the Illustrator 2026 SDK at
      `AI_SDK_ROOT`, the Visual Studio 2026 C++ workload, and CMake 3.28 or
      newer
  - *Met 11-28-26, on the third check*: the SDK, MSVC 14.51, Visual
    Studio's bundled CMake 4.3.1, and Windows SDK 10.0.26100. CMake is not on
    `PATH`; the build uses Visual Studio's copy under
    `Common7\IDE\CommonExtensions\Microsoft\CMake`.
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] `CMakeLists.txt` and `CMakePresets.json`, with the `win-x64`,
      `mac-universal` and `logic-only` presets and the `IPT_WITH_SDK`,
      `IPT_SPIKES` and `IPT_TEST_HOOKS` options (`CMakePresets.json`)
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] `cmake/AiSdk.cmake`, `Version.cmake`, `Pipl.cmake`, `Modules.cmake` and
      `Signing.cmake`
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] `core/resources/`: `pipl.json`, `exports.def`, `version.rc.in` and
      `Info.plist.in`, with numeric version fields from `cmake/Version.cmake`,
      which keeps the rules of `node tools/version.mjs derive`
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] A minimal `PluginMain` that logs startup and answers `core.hello` over
      the script transport
  - *Loaded in Illustrator 30.8.2 11-28-26*, with `core.suiteCheck` beside
    it: 30.8.2 hands over all 23 planned suites at the 31.0 SDK's versions
    (decision D15).
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] `tools/dev-install.ps1` and `tools/dev-install.sh`, which refuse to run
      while Illustrator is open
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] `tools/integration/run.ps1` with a `hello` scenario driven through COM
  - **Done 11-28-26**: the plugin loads in Illustrator 30.8.2 and answers
    `core.hello` through COM; `hello` and `suite-check` pass.
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] The S0 identifier sweep, written up in
      `.claude/spikes/S0-sdk-inventory.md`
  - *Done 11-28-26*: every identifier found or renamed except a layer move
    call and a document file setter, both with workarounds; the samples'
    build settings; the host checks; the build and the 30.8.2 load. The SDK
    is the 31.0 SDK (decision D15).
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] The macOS build files and `tools/integration/run.sh`, written and
      marked unverified (D11)
  - From: Initial Commit: Core and Settings `->` P1: Build Skeleton (S0)
- [x] The public module interface in `core/include/ipt/`: `Module.h`,
      `ModuleContext.h`, `Settings.h`, `SettingsSchema.h`, `Notice.h`,
      `Menus.h`, `Tasks.h`, `Edits.h`, `Docs.h`, `Input.h`, `Bridge.h`,
      `Log.h` and `Status.h` (`docs/module-authoring.md`)
  - *Done 11-28-26*, with `Host.h` and `Platform.h` for ctx.Host() and
    ctx.Platform(); `Input.h` waits for Scroll Boost (P10), when ctx.Input()
    has an implementation. The state interface is `StateSlice`.
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/lib`: the registry with static registration, the settings store
      with atomic writes and backups, schema validation, migrations, the
      log, version, envelope, router, debounce and paths
  - *Done 11-28-26*, plus `Files`, `Safety` (sentinel decision, failure
    budget), `Notifiers` (fan-out) and `StateStore`.
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` menus: the `Window › PowerToys` submenu and
      "PowerToys Settings…" in the Preferences menu group
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` notifiers: one SDK notifier per name, fanned out to enabled
      subscribers, inactive when nobody enabled listens
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` timer and `ctx.Tasks()`: defer, debounce and every, all
      cancelled on Disable
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` edit host: app context, undo modes stubbed to `Normal`
      until S6, the reentrancy guard and echo tagging
  - *Done 11-28-26*: inside a notifier callback, Run defers to the next idle
    tick; echoes are tagged until that tick.
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` document host: session-stable ids and per-document state
      cleared on close
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] `core/host` script-message transport for the bridge
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] Safe mode, the crash sentinel, the host-version gate and the failure
      budget (`docs/powertoys-settings.md`)
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] The `_template` module compiled into test builds, with an integration
      scenario for it
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] Native unit tests (Catch2 through `FetchContent`) for every core item
      in the core, with `third_party/nlohmann/json.hpp` vendored
  - **Done when**: `ctest` passes; the plugin starts with the template
    module registered; `settings.json` is created with defaults at the
    path in README's Settings.
  - *Done 11-28-26*: 59 test cases, 517 assertions; the plug-in starts with
    the template module in test builds; `settings.json` is written with
    defaults at that path. `third_party/nlohmann` was vendored in P1.
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] An integration scenario that plants a crash sentinel and finds safe
      mode at the next start
  - *Done 11-28-26*: `safe-mode.jsx`, in a start of its own
    (`// launch: crash-sentinel`), with `settings-file.jsx` and
    `template-module.jsx` beside it; all pass in 30.8.2.
  - From: Initial Commit: Core and Settings `->` P2: Core
- [x] The CSXS transport and the extension launcher in `core/host`
  - *Done 11-28-26*: it listens once CEP sends "AI CSXS PlugPlug Setup
    Complete" (about 20 s after Illustrator starts); a window asked for
    earlier opens then. In 30.8.2 all 63 callbacks of a check arrived on the
    main thread; small round trips took a median 15.6 ms (p95 16.6 ms), a
    256 KB echo 63 ms, and quotes, `<`, `&`, `]]>` and emoji came back
    intact. S3 measures this properly.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `ui/shared/bridge/`: `client.js`, `transport-csxs.js`,
      `transport-script.js` and `envelope.js`
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `ui/shared/kit/`: tokens, components, and the theme that follows
      Illustrator's UI brightness
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `ui/shared/keys.js`, a first version of key-capture normalization
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `ui/lib/CSInterface.js`, vendored from Adobe CEP Resources once its
      license is checked
  - *Not vendored, 11-28-26*: its notice ties use to "the Adobe license
    agreement accompanying it", and CEP-Resources carries only a PDF of
    Adobe's General SDK license, whose terms could not be confirmed for a
    public MIT repository. `ui/shared/cep.js` makes the same calls on the
    runtime's own `window.__adobe_cep__` instead.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] The settings window shell: the module list, and an About page with the
      version from `core.getInfo`
  - *Done 11-28-26*, with the safe-mode banner and its "Enable modules
    again" button already in.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `tools/gen-manifest.mjs` and `ui/CSXS/manifest.template.xml`, with the
      version read from `VERSION`
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] The UI dev install: `PlayerDebugMode`, the linked extension folder and
      `ui/.debug`
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] "PowerToys Settings…" opens the settings window
  - **Done when**: the menu item opens the window in Illustrator 30.8.2 and
    `core.hello` round-trips over CSXS.
  - *Done 11-28-26*: `window-open` and `window-roundtrip` pass; the window
    checked through its debug port shows the version from the core.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `core.bench.echo` for the S3 bench, in spike builds only
  - *Done 11-28-26*: compiled with `IPT_SPIKES=ON` only.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] UI unit tests for the bridge client with a fake transport
  - *Done 11-28-26*: 49 tests in `tests/ui` and `tests/tools`, with the
    script transport, key names, theme and manifest generator.
  - From: Initial Commit: Core and Settings `->` P3: Bridge and CEP Shell
- [x] `modules/spike-probes/`, built only with `IPT_SPIKES=ON`, under
      `Window › PowerToys › Spikes`, each probe writing JSON lines to
      `<logs>/spikes/Sx-YYYY-MM-DD.jsonl`
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S1 probe: the window and its ancestors under every wheel event and
      pointer-down, with "Next step" and "Back one step" menu items
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S2 probe: the menu dump, a draft `menu-commands.json`, the command
      sweep with a 5 s watchdog, the `SetItemCmd` test, palette open
      timings, and candidate default shortcuts (D9)
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S3 probe: the bench page and the callback thread log, over both
      transports
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S4 probe: the swatch-change logger and the scripted removal-safety
      checks
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S5 probe: the document-copy writer and its checks, with small, 50 MB
      and linked-image fixtures
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] S6 probes: edits in each write notifier and undo mode, the 200-step
      stress run, and the notifier sequence around undo and redo
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] Run the scripted parts of S2, S3, S5 and S6, and keep their logs in
      `.claude/spikes/logs/`
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] `.claude/spikes/SITTING.md`: numbered steps for S1, S4, the S2
      shortcut step, and the S5 cloud document and Recent Files checks
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] After the sitting: the S4 removal checks on a copy of
      `S4-sitting.ai`, then `collect-logs.mjs` for the sitting's logs
  - *Done 11-29-26*: on `S4-sitting-agent.ai`, the sitting's document (the
    `S4-sitting.ai` already there was the owner's and was left alone): every
    swatch a new document does not have, 85 (global, process, gradient and
    pattern, the library pattern in use among them), removed with and without
    its definition, 170 removals, all pixel for pixel the same after removal and
    after reopening. Logs collected, with document names in window titles now
    blanked too.
  - From: Initial Commit: Spikes `->` P4: Spike Probes and the Owner Sitting
- [x] `.claude/spikes/S1` to `S6` reports: question, method, data, answer,
      the design changed, and the fallback taken if any
  - *Done 11-29-26*: S1-window-detection, S2-menu-commands, S3-bridge,
    S4-swatch-origin, S5-write-copy and S6-edits, each with question, method,
    data, answer, the design changed and the fallback.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The design sections edited to match, each change marked with a
      `Changed after Sx` line
  - *Done 11-29-26*: 1.1, 1.4, 1.7, 3.2, 3.4, 3.5, 3.6, 3.8, 4.1 and 5.6, D5 and
    D9.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] `core/platform/window-classes.json` from the S1 data
  - *Done 11-29-26*: eight rules, first match wins, walking up from the window
    under the pointer; macOS empty until a Mac is available.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The bridge transport choice, from S3
  - *Done 11-29-26*: CSXS by default; bulk methods over the script transport.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The palette window type, from S2
  - *Done 11-29-26*: `Modeless`, kept loaded and shown by window handle; the
    show time is measured in P12.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The snapshot write path, from S5
  - *Done 11-29-26*: `WriteDocumentWithOptions` with the batch export flag,
    which keeps copies out of Recent Files.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The `EditHost` rules, from S6
  - *Done 11-29-26*: six rules in `S6-edits.md`; P6 encodes them.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] This file updated with what the spikes found
  - **Done when**: each spike has an answer or a fallback in effect, and no
    design section disagrees with a report.
  - *Done 11-29-26*: P6, P8 to P12 and the beyond-scope items changed to match.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The probes left in place behind `IPT_SPIKES`, for re-runs after
      Illustrator updates
  - *Done 11-29-26*: with the new `batch` copy way, the `move` keep-last way,
    and the `S2-hide`, `S5-write -RecentOnly` and `S6-edits -MenuUndoOnly` runs.
  - From: Initial Commit: Spikes `->` P5: Spike Readout
- [x] The schema form for every type in `docs/module-authoring.md`, with
      `keyCombo` through `keys.js` and `path` through CEP's folder dialog
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] Live apply after 300 ms without typing, with the core's validation
      message under each refused field
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] The first-run page, listing every module with its summary and switch
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] Per-module status, the safe-mode banner, "Reset to defaults" and the
      "Open docs" links
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] Light and dark themes from Illustrator's brightness, following its
      theme-changed event
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] `EditHost` from the S6 rules: deferred edits run through a hidden
      core menu item invoked with `InvokeMenuAction`, checked to give them
      an undo context; until it does, deferred edits are repairs safe to
      repeat, and `silent` is used only inside an existing context
  - *Done 11-29-26*: the hidden menu item gave no undo step of its own
    either (`InvokeMenuAction` from idle time runs in the timer's context),
    so deferred edits are posted to the OS event loop and run in an app
    context the core pushes; `edit-context.jsx` shows Normal, Merge and
    Silent behave as named.
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] On document open, the core removes layers tagged `ipt.decorative`
      whose module is off (S6: a background Save can keep the marker)
  - *Done 11-29-26*: `ctx.Docs()` tags layers with `ipt.decorative` and
    `ipt.owner`; on open, empty ones of modules that are off are removed and
    ones holding art untagged, with the modified state kept
    (`decorative-layers.jsx`).
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] The bridge after S3: an `invalid` error for a request over
      `kMaxRequestBytes` instead of no answer, and methods marked `bulk`
      sent over the script transport
  - *Done 11-29-26*: the refusal is addressed to its sender from the
    request's first bytes; `core.hello` lists the bulk methods
    (`MethodOptions::bulk`).
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] An integration scenario that switches the template module off,
      restarts, and finds it still off
  - **Done when**: that scenario passes, and so does every Settings check
    in `tests/manual/` that automation can reach.
  - *Done 11-29-26*: `template-persist.jsx`, then `template-restart.jsx`
    in a second start; `settings-form.mjs` drives every control through the
    window's debug port, and `safe-mode-banner.mjs` checks the banner.
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] The macOS side of the settings work, written and marked unverified
  - *Done 11-29-26*: `MainLoopMac.mm`; the window, the form and key
    capture are shared code with macOS key names.
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] `tests/manual/powertoys-settings.md`, the Settings checklist
  - From: Initial Commit: Core and Settings `->` P6: Core and Settings,
    Complete
- [x] `docs/powertoys-settings.md`, its quickstart and its cheatsheet
  - From: version.control = null
- [x] `docs/module-authoring.md`: the interface, the context, the steps and
      the rules
  - From: version.control = null
- [x] The settings form added to the PowerToys Settings line in `CHANGELOG.md`
  - From: version.control = null
- [x] The module, with the `Edit › Copy Color` submenu: Copy Fill, Copy
      Stroke, and the Copy Fill As and Copy Stroke As submenus
  - *Done 11-29-26*: the submenu sits after the paste commands (the SDK's
    "Clipboard" group refused items); `MenuAnchor::EditCopyColorSubmenu`.
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] The formats: HEX, RGB, CMYK, HSL, and CSS custom properties (D10),
      with every style setting in `docs/color-copy.md`
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] Color resolution through `AIColorConversionSuite`: process, global and
      spot colors with tints, gradient stops, and lists in stacking order
      with dedupe
  - *Done 11-29-26*: a gray paint is ink, converted as `1 - gray`; Lab
    spot colors match Illustrator's conversion; lists come top of the
    stacking order first.
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] The clipboard on Windows and macOS through `ctx.Platform()`, with three
      retries over 100 ms
  - *Done 11-29-26*: `ctx.Platform().SetClipboardText` and `Beep`; on
    Windows the open is retried for up to 50 ms, since clipboard history
    holds it briefly after each change, then the module retries on idle
    ticks.
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] Default shortcuts from `fillShortcut` and `strokeShortcut`
  - *Done 11-29-26*: none by default (S2); a setting is applied at the next
    start, checked by `color-copy-shortcut.jsx` after a restart.
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] Unit tests for every format and rounding rule
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] An integration scenario that copies fill and stroke from RGB and CMYK
      fixtures
  - **Done when**: the clipboard text matches the expected values in both
    fixtures.
  - *Done 11-29-26*: `color-copy.jsx`, with expected values from
    `app.convertSampleColor`; the clipboard is read and put back through
    `test.clipboard`.
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] The macOS side, written and marked unverified
  - *Done 11-29-26*: `ClipboardMac.mm` (unverified).
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] `modules/color-copy/tests/manual.md`
  - From: Initial Commit: Color Copy `->` P7: Color Copy
- [x] `docs/color-copy.md`, its quickstart and its cheatsheet
  - From: version.control = null
- [x] The Color Copy line in `CHANGELOG.md`
  - From: version.control = null
- [x] The module and its scheduler: interval, idle gating, size and free-disk
      limits; the active document written, a background one when it is
      next active (S5)
  - *Done 11-29-26*: a change is any new undo step ("AI Undo New
    Transaction Notifier") or an undo or redo; a document saved since is
    skipped; checked once a second for the front document only.
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] The write from S5: `WriteDocumentWithOptions` with the save-a-copy,
      suppress-UI and batch export flags, so the copy stays out of Recent
      Files; no `pdfCompatible` setting
  - *Done 11-29-26*: an untitled document has no native options, so that
    write opened the Illustrator Options dialog; untitled documents go
    through the export action with native options and dialogs off; that can
    mark them saved, so their unsaved state is put back and checked again on
    the next idle ticks.
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] Naming with the 8-hex path hash, sanitized for both systems, with long
      Windows paths in the `\\?\` form
  - *Done 11-29-26*: `core/lib/Files` takes the `\\?\` form past 240
    characters; the write goes to a short temporary name in the snapshot
    folder, renamed into place.
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] Pruning that deletes only files matching the naming pattern, oldest
      first
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] Menus: Snapshot Now, Open Snapshot Folder, and Open This Document's
      Snapshots
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] Unit tests for naming, sanitizing and pruning order
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] An integration scenario that modifies a fixture and waits one 1-minute
      interval
  - **Done when**: the snapshot is found, the original's `fullName` and
    `saved` are unchanged, and pruning keeps exactly `maxPerDocument`.
  - *Done 11-29-26*: `snapshot-saver.jsx`, the first snapshot about 60 s
    after the change; it also covers an untitled document.
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] The macOS side, written and marked unverified
  - *Done 11-29-26*: no code of its own; paths and free space go through
    `std::filesystem`.
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] `modules/snapshot-saver/tests/manual.md`
  - From: Initial Commit: Snapshot Saver `->` P8: Snapshot Saver
- [x] `docs/snapshot-saver.md`, its quickstart and its cheatsheet, including
      how snapshots differ from Illustrator's Data Recovery
  - From: version.control = null
- [x] The Snapshot Saver line in `CHANGELOG.md`
  - From: version.control = null
- [x] The planner in `native/logic/`: the layer list in, the actions out
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] End Marker mode: the tagged marker kept last by `ReorderArt` of its
      layer group (never deleted and re-inserted, S6), its properties
      restored, duplicate markers merged, and a marker that receives art
      adopted
  - *Done 11-29-26*: the marker is the module's decorative layer
    (`ctx.Docs().MarkDecorative`), so no tag of its own is needed.
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] The current-layer guard, and `Layer 1` created above a lone marker
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] Bottom Highlight mode: original colors kept in memory and in the layer
      dictionary, and Layer Options changes adopted
  - *Done 11-29-26*: a core convention now, `ctx.Docs().RecolorLayer`;
    the core keeps the layer's own color and notices a Layer Options change.
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] Save handling, best effort (S6): strip and restore in the write
      notifiers, which keeps the marker out of Save As, Save a Copy, script
      saves and snapshots but not a background Save; the docs say so
  - *Done 11-29-26*: through `ctx.Edits().RunDuringWrite`, the core's
    new call for edits that must run inside the write notifiers.
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] Switching modes or switching off removes every marker and restores
      every color in every open document
  - *Done 11-29-26*: the front document at once; the core cleans every
    other open document when it next comes forward, rather than switching
    windows to reach it.
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] Planner unit tests for every edge case in `docs/layers-bottom-cue.md`
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] Integration scenarios for reorders, saves and switching off
  - **Done when**: the marker stays last through 50 scripted reorders; a
    saved file reopened with the module paused has no marker; `saved` is
    true right after a save; switching off removes every marker.
  - *Done 11-29-26*: `layers-bottom-cue.jsx`; it also found that an echo
    window lasting to the next idle tick swallowed a script's change made
    right after one of our edits (now it ends with the edit's context).
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] The macOS side, written and marked unverified
  - *Done 11-29-26*: no code of its own; SDK calls only.
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] `modules/layers-bottom-cue/tests/manual.md`
  - From: Initial Commit: Layers Bottom Cue `->` P9: Layers Bottom Cue
- [x] `docs/layers-bottom-cue.md`, its quickstart and its cheatsheet,
      including what scripts that read the last layer now see
  - From: version.control = null
- [x] The Layers Bottom Cue line in `CHANGELOG.md`
  - From: version.control = null
- [x] `core/platform/win/InputHookWin.cpp`: the `WH_GETMESSAGE` thread hook,
      rewriting wheel deltas with remainders and clamping
  - *Done 11-29-26*: with `core/lib/WheelScale` for the leftovers; Ctrl and
    Shift come off the message for `consumeModifier` (Alt is not part of it).
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] `core/platform/mac/InputMonitorMac.mm`: the local scroll-wheel monitor,
      line and pixel fields, and momentum locked to the gesture's factor
  - *Done 11-29-26*: unverified; macOS has no window rules yet, so every
    window is Other there.
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] The window classifier on both systems, reading
      `core/platform/window-classes.json`
  - *Done 11-29-26*: `core/lib/WindowRules`, the file embedded at build
    time; a copy in the settings folder replaces it.
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] `ctx.Input()`: `OnWheel` and `OnPointerDown`, off when no enabled
      module asks, behind one kill switch
  - *Done 11-29-26*: the switch is the core setting `allowInputHooks`.
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] The module: multiplier, modifier and acceleration activation,
      `consumeModifier`, the `allExceptCanvas` and `everywhere` scopes (no
      `layersPanelOnly`, S1) and horizontal scrolling
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] The key-capture box in `ui/shared/keys.js`, finished, with UI unit
      tests
  - *Done 11-29-26*: finished in P6 (`createKeyCapture`, tested there).
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] Scroll-math unit tests: scaling, remainders, clamping, velocity, ramp
      and the gesture-locked factor
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] A Windows scenario that posts `WM_MOUSEWHEEL` through `SendInput` over
      a panel and over the canvas
  - **Done when**: the deltas the hook produced read back through a test
    hook as expected, and switching off removes the hook.
  - *Done 11-29-26*: `scroll-boost.jsx` posts the messages to
    Illustrator's own windows instead of `SendInput`, so a test run never
    moves the person's mouse or sends keys to another program.
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] `modules/scroll-boost/tests/manual.md`
  - From: Initial Commit: Scroll Boost `->` P10: Scroll Boost, With the Core
    Input Service
- [x] The full integration suite passing again with Scroll Boost in
  - *Done 11-29-26*: runs hung or crashed in Layers Bottom Cue. Three
    causes: the core read layers inside the document notifiers (now a
    debounced idle task; notifier handlers never read the document), a
    forced redraw after every edit let a script call run inside it (gone),
    and Illustrator itself faults when a script closes the last document
    and adds one in the same call, or calls in while it is still starting
    (scenarios keep a document open across such a change; the runner waits
    for CEP before the first scenario). It also hung inside
    `documents.add()` now and then while our settings window was open, with
    none of our code running: the runner closes our windows after each
    scenario, and the P17 sitting checks it.
  - From: P10: Scroll Boost, With the Core Input Service
- [x] `docs/scroll-boost.md`, its quickstart and its cheatsheet, naming
      Illustrator's own modifier gestures and the macOS Accessibility Zoom
      conflict (D8)
  - From: version.control = null
- [x] The Scroll Boost line in `CHANGELOG.md`
  - From: version.control = null
- [x] The baseline and diff of each document's swatch list, kept per
      document
  - *Done 11-29-26*: kept per document from when it opens, is new or comes
    forward; read in a debounced task after each swatch notice, never inside
    the notifier (P10), and taken as it is after the person's Undo or Redo.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] The classifier in `native/logic/`, S4's rule: allowlist and
      protected groups kept; a library side effect is a new swatch after a
      pointer-down in a `cepPanel` not ours within `originWindowMs`, with no
      menu command between, that the selection is then painted with;
      everything else kept
  - *Done 11-29-26*: `native/logic/Guard`. Every HTML panel counts as not
    ours: PowerToys has none yet (its settings window is a `cepWindow`).
    "No menu command between" watches the commands S4's probe watched
    (Paste and its variants, Place, Make Pattern, Recolor Artwork, the
    Color Guide, the Swatches panel menu). The input hook now classifies
    a click by the HTML panel's own window, which belongs to the CEP
    process; before, every such click counted as Other.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] Actions per kind: `quarantine` by default (S1's fallback) or
      `remove` (D5), pattern definitions never deleted, spot colors kept
      unless `guardSpotColors`
  - *Done 11-29-26*: quarantine moves the swatch into a swatch group made
    when needed; remove keeps a global's custom color defined, so art stays
    linked. The cleanup is joined to the step before it (`MergeWithUser`,
    which `edit-context.jsx` checks). A script's changes do not make the
    single step a library apply makes, so one scripted Undo took back the
    paint with the move in only some runs; Ctrl+Z after a real library
    apply is row 2 of the manual checklist, for the P17 sitting.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] The cleanup history, "Undo Last Cleanup" and "Trust Current Swatches"
  - *Done 11-29-26*: 20 entries in `state.json`. Undo Last Cleanup works on
    this session's cleanups of the front document (names such as
    Untitled-1 come back every session), and makes removed colors and
    gradients again from what was recorded; an unused pattern cannot come
    back.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] "Clean Now", with the list confirmed in the settings window before
      anything is removed
  - *Done 11-29-26*: proposes guarded swatches named like a library's
    sections; the menu item opens PowerToys Settings on Swatch Guard's page
    (`ctx.Bridge().OpenSettings`, new).
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] Custom settings pages: `ui.settingsPage` in `module.json` names an
      ES module under `ui/` exporting `render(container, api)`, which the
      settings window shows below the generated form
  - *Done 11-29-26*: the path is checked in the manifest and again in the
    window; `api.module`, `api.settings`, `api.request` and `api.on`, whose
    events end when the page is drawn again. `settings-module-page.mjs`
    checks it in the real window, opened there by Clean Now's menu item.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] The "Recent cleanups" list on the settings page
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] Classifier unit tests replaying every S4 log sequence with its expected
      decision
  - *Done 11-29-26*: `tests/native/s4-sequences.json` holds the 13 changes
    of the S4 sitting that added swatches; the window under each click is
    classified by the shipped rules, as the hook does.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] Integration scenarios for deliberate swatches and quarantine mode
  - **Done when**: no swatch added deliberately by script is removed, and
    quarantine mode moves library swatches into its group.
  - *Done 11-29-26*: `swatch-guard.jsx` (27 checks), with `test.pointer`
    standing in for the Libraries panel click; it also covers the remove
    action, Undo Last Cleanup, the allowlist, spot colors, the time window
    and Clean Now. A script's swatch changes are noticed only once
    Illustrator has taken in the whole call, so the scenario widens the
    window to 3 s.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] The macOS side, written and marked unverified
  - *Done 11-29-26*: no code of its own; the macOS input monitor classifies
    every window as Other until D11's sitting, so nothing is cleaned up on
    its own there.
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] `modules/swatch-guard/tests/manual.md`
  - From: Initial Commit: Swatch Guard `->` P11: Swatch Guard
- [x] `docs/swatch-guard.md`, its quickstart and its cheatsheet
  - From: version.control = null
- [x] The Swatch Guard line in `CHANGELOG.md`
  - From: version.control = null
- [x] The catalog: `data/menu-commands.json` (the 521 ids from S2) merged
      by id with the menu items `AIMenuSuite` enumerates, which give labels,
      shortcuts and enabled state
  - *Done 11-29-26*: no `data/menu-commands.json`: the catalog comes from
    the SDK's `AIMenuCommandString.h`, which may not be kept in the
    repository, so `module.cmake` makes it at build time (523 commands)
    and embeds it. 309 of about 800 menu items share a catalog id and give
    the label and shortcut; the shortcut is in the item's text after a
    backspace character. The other items are listed as plug-in commands,
    PowerToys' own run through `ctx.Menus().RunItem`. Help > Debug is
    left out.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] The palette window from S2: `Modeless`, opened once and kept loaded,
      shown and hidden by window handle through `ctx.Platform()`, keyboard
      only, near the top of Illustrator's window; show to first frame timed
      from inside the page, under 150 ms or the native window comes next
  - *Done 11-29-26*: 46 to 52 ms from the show call to the first frame, so
    no native window. It opens the first time it is asked for, not at
    startup (a CEP window open all session is one Illustrator has hung
    with, P10), and is shown and hidden through
    `ctx.Platform().ShowOwnWindow` by its title; a click outside puts it
    away once it has had the keyboard.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] `ui/command-palette/fuzzy.js`: word starts, consecutive letters,
      prefix, initials, the menu path at a lower weight, and recency
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] Recent commands kept in `state.json`
  - *Done 11-29-26*: under `recents`, `recentCount` long.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] The execution path from S2: `InvokeMenuAction`, then
      `app.executeMenuCommand` for ids without a command-manager entry;
      disabled commands shown as unavailable once their enabled state is
      shown to be current outside an open menu; failures shown the next
      time the palette opens
  - *Done 11-29-26*: the enabled state read outside an open menu is not
    current (Print read enabled with no document open), so no command is
    shown as unavailable; Illustrator decides when it runs, and a refusal
    is shown the next time the palette opens. The script path for ids
    without a command-manager entry is written but no scenario runs one.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] The default shortcut Ctrl+Alt+Shift+Q (D9, S2), set with `SetItemCmd`
  - *Done 11-29-26*: `command-palette.mjs` reads it from the menu item.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] Fuzzy and catalog unit tests, with 2,000 commands searched in under
      5 ms
  - *Done 11-29-26*: 10 Node tests (2,000 commands searched in about
    0.5 ms each, median) and 6 Catch2 cases.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] An integration scenario that opens the palette through the bridge and
      runs a harmless command
  - **Done when**: the command runs (for example Show Rulers) and its effect
    is checked.
  - *Done 11-29-26*: `command-palette.mjs` runs Select > All from the
    palette (the rectangle is selected afterwards) rather than Show
    Rulers, whose effect a script cannot read; it also times the show
    and checks Esc, the recent list and the default shortcut.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] The macOS side, written and marked unverified
  - *Done 11-29-26*: `core/platform/mac/OwnWindowsMac.mm`, unverified.
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] `modules/command-palette/tests/manual.md`
  - From: Initial Commit: Command Palette `->` P12: Command Palette
- [x] `docs/command-palette.md`, its quickstart and its cheatsheet
  - From: version.control = null
- [x] The Command Palette line in `CHANGELOG.md`
  - From: version.control = null
- [x] Swatch Guard tells the panel's own clicks from the Libraries panel's:
      both are HTML panels to the input hook, so until then a swatch made and
      painted from the panel within the time window would count as a library's
  - *Done 11-29-26*: the panel tells the core of each pointer-down
    (`core.panelPointer`), which hands it to the modules after the hook's
    own, marked `ours`; Swatch Guard then counts it as no panel click
    (`swatch-guard.jsx` checks it).
  - From: P11: Swatch Guard
- [x] The CEP panel `com.illustratorpowertoys.layers`, opened from
      `Window › PowerToys` and Window › Extensions
  - *Done 11-29-26*: a `Panel` extension, `layers`, port 8705 in
    `ui/.debug`.
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] The lazy tree: session-scoped ids, paging, and `stale` answers for
      handles no longer valid
  - *Done 11-29-26*: `native/logic/Tree` (11 Catch2 cases); ids from a
    handle map, cleared with the document; `ValidArt` before a handle is
    used, `stale` when it is not.
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] Deltas coalesced for 50 ms over expanded subtrees, with a reset when a
      delta would be larger than a resend
  - *Done 11-29-26*: not on Illustrator's idle timer, which went seconds
    without a tick with Illustrator in the background, and not on a timer
    of our own either (Windows slows a background program's timers): a
    change is walked at the next turn of the event loop
    (`ctx.Tasks().Soon(0)`, new), and only a storm, a fourth walk within
    50 ms, waits for the 50 ms timer. Adds and new layers were sent 25 to
    60 ms after their notice.
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] `virtual-list.js` and `tree-store.js`: virtualization, row height,
      indent, bottom padding, the end rule and the wheel multiplier
  - *Done 11-29-26*: rows drawn are kept by index, so a scroll step makes
    only those coming into view (median 0.7 ms a draw, 6 ms at most).
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] Names, layer colors, icons by kind, template and non-printing styles,
      the no-document state and the module-off state
  - *Done 11-29-26*: isolation mode is not shown yet (the whole document
    is listed).
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] Unit tests for the tree diff, the tree store and the virtual list
  - *Done 11-29-26*: 11 Catch2 cases and 11 Node tests.
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] `tools/integration/fixtures/make-large-doc.jsx` and the phase A
      budgets
  - **Done when**: 100 top-level layers and a 10,000-object layer expand and
    scroll smoothly, and edits in the native panel show within 200 ms.
  - *Done 11-29-26*: `custom-layers-panel.mjs`: 1,000 layers load in 23 to
    44 ms (150), a 10,000-object layer opens to its first page in 12 to
    130 ms (300). A script's rename of a layer kept Illustrator's main
    thread busy for a second or two around its notice (in the background),
    so the 200 ms for an edit in the native panel is the manual
    checklist's row 4, with Illustrator in front.
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] `modules/custom-layers-panel/tests/manual.md`, extended in each phase
  - From: Initial Commit: Custom Layers Panel `->` Phase A: Read-Only Tree
    (P13)
- [x] `docs/custom-layers-panel.md`, its quickstart and its cheatsheet,
      extended in each phase
  - From: version.control = null
- [x] The Custom Layers Panel line in `CHANGELOG.md`
  - From: version.control = null
- [x] Visibility and lock toggles, with Alt-click for all the others
  - *Done 11-29-26*: `custom-layers-panel.set {id, what, value | others}`;
    Alt-click decides from the document, over every row under the same
    parent (past a Show more row too), and leaves layers a module keeps
    for itself alone. Rows under a hidden or locked row show a faint
    eye or lock.
  - From: Initial Commit: Custom Layers Panel `->` Phase B: Toggles and
    Rename (P14)
- [x] Rename by double-click: Enter saves, Esc cancels
  - *Done 11-29-26*: `custom-layers-panel.rename {id, name}`. A layer's
    empty name leaves the old one; an object's is its default again;
    clicking elsewhere saves. The row being renamed is kept through
    redraws, input and all.
  - From: Initial Commit: Custom Layers Panel `->` Phase B: Toggles and
    Rename (P14)
- [x] One labeled undo step per action
  - **Done when**: each action matches the native panel's result and undoes
    in one Ctrl+Z.
  - *Done 11-29-26*: each edit runs at the next turn of the event loop
    (`ctx.Tasks().Soon(0)`), in an app context of its own, so it is one
    undo step named "PowerToys: Hide", "Show All", "Lock Others",
    "Rename" and so on. `custom-layers-panel-edits.mjs` (40 checks)
    compares each with Illustrator's scripting and counts the undo
    steps (`AIUndoSuite::CountTransactions`); one `app.undo()` takes
    each back. A click took 5 to 19 ms to the core's word that it was
    made, and up to 0.7 s right after a script's Undo in the
    background; the manual checklist's row 34 looks with Illustrator
    in front.
  - From: Initial Commit: Custom Layers Panel `->` Phase B: Toggles and
    Rename (P14)
- [x] Click selects, Shift-click selects a range, and Ctrl-click or
      Cmd-click toggles
  - *Done 11-29-26*: `custom-layers-panel.select {ids, mode: replace |
    add | toggle}`, the clicked row last, whose layer becomes current; a
    layer's row is `SelectArtOnLayer`, a group's selects all in it (its
    own bit does not hold: Illustrator sets a container from what is in
    it). Hidden or locked rows are refused and the selection stays. A
    silent edit, so no undo step.
  - From: Initial Commit: Custom Layers Panel `->` Phase C: Selection Sync
    (P15)
- [x] A selection made on the canvas highlights its rows, scrolls the first
      into view, and marks ancestors as partial
  - **Done when**: selection matches both ways across 1,000 selected
    objects in under 100 ms.
  - *Done 11-29-26*: the event `custom-layers-panel.selection {version,
    cause, selected, partial, current}`, apart from the rows, read from
    each row's own selection bits (0.15 ms). 1,000 objects: a
    Shift-click to the panel's word in 30 ms; a script's Select All
    sent 21 to 36 ms after the notice (`custom-layers-panel-selection.mjs`,
    27 checks). Contexts the core pushes for bridge requests and `Soon`
    tasks now start silent: Illustrator settled a selection inside the
    next request's context, which made an undo step of nothing.
  - From: Initial Commit: Custom Layers Panel `->` Phase C: Selection Sync
    (P15)
- [x] Drag above, below or into a row, with the drop indicator, auto-scroll
      at the edges, and multi-row drag
  - *Done 11-29-26*: pointer events, not HTML drag and drop (`drag.js`, 6
    Node tests): the middle half of a layer or group drops into it, and
    just under an open one at its top inside. `custom-layers-panel.move
    {ids, target, place}` moves objects and layers alike with
    `ReorderArt` (a layer into a layer becomes a sublayer); held at an
    edge, the list scrolled 650 px in 0.6 s with 1,000 layers.
  - From: Initial Commit: Custom Layers Panel `->` Phase D: Drag to Reorder
    (P16)
- [x] Refusals for locked targets and invalid drops: into a compound path,
      or a clip path out of its group
  - *Done 11-29-26*: `native/logic/Move` (6 Catch2 cases); the panel
    shows at once, in red, what it can tell (objects at the top level, a
    layer into a group, a locked destination), and the core checks every
    rule, again when it makes the move. Rows dropped into a clipping
    group go under its clipping path.
  - From: Initial Commit: Custom Layers Panel `->` Phase D: Drag to Reorder
    (P16)
- [x] One undo step per reorder
  - **Done when**: reorders match the native panel, undo in one step, and
    never lose art.
  - *Done 11-29-26*: `custom-layers-panel-move.mjs` (39 checks) compares
    each drop with Illustrator's scripting, counts every object, and
    takes it back with one `app.undo()`.
  - From: Initial Commit: Custom Layers Panel `->` Phase D: Drag to Reorder
    (P16)
- [x] Every budget re-measured
  - *Done 11-29-26*: in one full run: 1,000 layers load in 44 ms; a
    10,000-object layer's first page in 132 ms; edits sent 20 to 60 ms
    after their notice; 1,000 selected in 25 to 35 ms; Bottom Cue's check
    with 1,002 layers 5.6 ms; Swatch Guard's diff with 2,067 swatches
    2.7 ms; the plug-in's own time at startup 9 ms; the input hook 3 to 5
    microseconds a wheel event on average, 32 to 90 for the first of a
    burst (it was 39 to 43 on average before a burst kept the window under
    the point). New `budgets.jsx` for the last four.
  - From: Initial Commit: Custom Layers Panel `->` Phase D: Drag to Reorder
    (P16)
- [x] Layers Bottom Cue repairs after a reorder made from the panel:
      `Notice::selfInflicted` is set for any module's edit, and Bottom Cue
      skips those notices, so a layer dragged below its marker here would
      stay there; make the flag the editing module's own
  - *Done 11-29-26*: `Notice::selfInflicted` is the editing module's own:
    the router hands each subscriber its own copy, and the edit host
    keeps the owners of the tick's edits. A layer dropped under the
    marker is put back above it, in the drop's undo step.
  - From: Initial Commit: Custom Layers Panel `->` Phase D: Drag to Reorder
    (P16)
- [x] Any missing integration scenarios, so every module covers switching
      on, its main behavior, its main edge case, and switching off with no
      trace left
  - *Done 11-29-26*: five scenarios now also switch their module off and
    check nothing of it is left: Color Copy (the clipboard left alone),
    Snapshot Saver and Swatch Guard (no timer; a library apply left as
    it is), the Command Palette (it does not show) and the Custom Layers
    Panel (it says so, and offers its settings).
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] A full integration run, with results in
      `build/integration-results.json`
  - *Done 11-29-26*: three full runs, 26 passed and the two opt-in
    scenarios (`perf-fixtures`, `soak-settings`) skipped in each; results in
    `build/integration-results.json`.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] The performance run on every fixture, against the budgets
  - *Done 11-29-26*: `perf-fixtures.mjs` (`IPT_PERF=1`, 15 checks): with
    50,000 and 100,000 objects in sublayers, the panel loads in 8 and 9 ms,
    opens a sublayer in 31 and 33 ms, draws in 7.3 ms at most, pages are
    56 KB, and changes and selections are sent 6 to 11 ms after
    Illustrator lets the walk run (it finishes the script that made them
    first: 229 to 421 ms, recorded). It also found two panel bugs, fixed:
    a load that timed out during a long script stayed an error, and a
    reset that came during a load was lost. The other budgets are P16's
    (the budgets in `docs/module-authoring.md`).
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] `tests/manual/README.md`: how to run the checklists, and the results
      table per build
  - *Done 11-29-26*: the nine lists (204 rows), the sitting's setup and
    order, and the results table for 1.0.0-alpha.0.0.0 to fill in;
    `wheel-cost.jsx` and `suite-check.jsx` for the sitting's two extra
    checks.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] The full integration run's remaining intermittent fault: about one
      run in five, Illustrator crashes or hangs in `layers-bottom-cue.jsx`
      right after a document closes, in a call that goes on working with
      another document
  - **Done when**: it is either gone (by a change in the core or the
    scenario, shown over ten full runs) or shown to happen without
    PowerToys and written down as Illustrator's.
  - *Noted 11-29-26*: Illustrator's own `AIGeneral` log names an access
    violation on the script's thread; P10 showed the same fault without the
    plug-in when the last document closes and another is added. Making every
    close end its step in that scenario and in decorative-layers made both
    fail in new ways (a reopened file left modified), so they keep P10's
    layout.
  - *Done 11-29-26*: not seen in ten full runs in a row, P13's last two
    to P17's three (one of them failed another check, fixed in P15). No
    single change is known to have ended it; the core's contexts started
    silent and per-module echoes came in between.
  - From: P11: Swatch Guard
- [x] In the sitting, with PowerToys Settings open, a script that adds,
      edits and closes documents for a few minutes: does Illustrator hang?
  - **Done when**: the answer is written down, and if it hangs, whether it
    also does with another CEP panel open instead and PowerToys removed.
  - *Noted 11-29-26*: in P10's runs Illustrator hung inside
    `documents.add()` now and then while the settings window was open, with
    none of the plug-in's code running (a call trace showed it); the runner
    now closes our windows after each scenario, so the suite no longer
    shows whether a person could meet it.
  - *Answered 11-29-26*: no hang. `soak-settings.mjs` (`IPT_SOAK=1`) added,
    edited and closed documents for 4 minutes, 134 rounds, with PowerToys
    Settings open; the slowest round took 2.3 s. So the second half
    (another CEP panel, PowerToys removed) is not needed.
  - From: P10: Scroll Boost, With the Core Input Service
- [x] The ZXP signing script for the CEP extension, self-signed in alpha
  - *Done 11-29-26*: `tools/package.mjs` signs the staged extension with
    ZXPSignCmd (a certificate from `IPT_ZXP_CERT` and `IPT_ZXP_PASSWORD`,
    or a self-signed one made for the run and deleted after), verifies the
    `.zxp`, unpacks it over the folder and verifies that; a timestamp only
    with `IPT_ZXP_TSA`.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [x] `installer/windows/illustrator-powertoys.iss`: a checkbox per
      Illustrator version found, admin required, refused while Illustrator
      runs, and an uninstaller that offers to remove settings
  - *Written 11-29-26*: Illustrator's `ILST_` uninstall entries and the
    usual folder; 2026 checked, others listed as not tested; the plug-in
    copied into each chosen `Plug-ins` and taken out of any no longer
    chosen; the CEP extension for every user; uninstall asks, No by
    default. Not compiled yet: the item in `## Current`.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [x] `installer/macos/`: `build-pkg.sh`, `distribution.xml`,
      `scripts/postinstall` and `uninstall.sh`, built when a Mac is
      available
  - *Written 11-29-26*: also `scripts/preinstall` (refused while Illustrator
    runs) and `INSTALL.txt`; the plug-in bundle is not relocatable; signed
    with `IPT_INSTALLER_IDENTITY`. Checked with `bash -n` and an XML parse;
    built on a Mac in M1.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [x] The zip layouts and `INSTALL.txt` for both systems, with a zip install
      that works by following `INSTALL.txt` exactly
  - *Done 11-29-26*: one `illustrator-powertoys` folder holding
    `Plug-ins\illustrator-powertoys`, `CEP\com.illustratorpowertoys`,
    `INSTALL.txt` and `LICENSE.txt` (and `uninstall.sh` on macOS). On
    Windows the zip of the release build was installed by its steps with
    CEP's debug mode off: 7 modules started, and PowerToys Settings, the
    Command Palette and the Layers panel opened from the signed extension
    with no error logged; its Uninstall steps left nothing.
  - From: Initial Commit: Testing, Packaging and Docs `->` P18: Packaging
    and Release Tooling
- [x] `tools/check-drift.mjs`: no version literal outside `VERSION` except
      the newest `CHANGELOG.md` heading, no U+2013 or U+2014 in tracked
      text, and generated files current
  - *Done 11-29-26*: tests and planning files are data and history and not
    looked at; the CEP manifest must be makeable; `gen-docs.mjs --check`
    covers the docs (P19). 6 Node tests.
  - From: version.control = null
- [x] `.github/workflows/ci.yml`: the `logic`, `ui`, `docs` and `version`
      jobs
  - *Done 11-29-26*: `actions/checkout@v7` and `actions/setup-node@v7`
    (current majors), Node 24; the docs job runs `gen-docs.mjs --check`,
    which P19 writes.
  - From: version.control = null
- [x] `.github/workflows/release.yml`: a draft pre-release from a tag, with
      the matching `CHANGELOG.md` section as notes
  - *Done 11-29-26*: refuses a tag that is not `v` and `VERSION`; notes from
    `node tools/version.mjs notes` (new, 3 tests).
  - From: version.control = null
- [x] The test sitting (D16): every module's manual checklist on Windows,
      and the results table filled in
  - *Done 11-29-26*: driven by the agent with `desk.ps1` in an Illustrator
    it started, the settings folders copied first and put back after. 196
    of 204 rows passed on the fixed build; 8 not run (a touchpad, a Mac,
    the owner's Creative Cloud library); none failed. Results and
    failures in `tests/manual/README.md`.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] Fixes for every failure the test sitting finds, before P18 starts
  - *Done 11-29-26*: eight, each run again on the fixed build. PowerToys
    Settings asks CEP for Tab; the Command Palette gets the keyboard every
    time it shows and hides only on a blur it does not get back; Snapshot
    Saver retries a failed write an interval later, not every second;
    Scroll Boost's and Swatch Guard's warnings follow the input hook
    setting; Clean Now… brings its list into view, and alike swatches are
    each moved; the Custom Layers Panel starts a rename on a real
    double-click and acts on its eye and lock as the button goes down.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] The input hook's time for a wheel event with Illustrator in front, in
      the sitting: 3 to 5 microseconds on average in the background, but 32
      to 90 for the first of a burst, which finds the window under the point
  - *Done 11-29-26*: in front, events more than a quarter of a second apart
    took 44 to 360 microseconds each, the window lookup's hit tests. The
    hook now takes a wheel message's own window and keeps it while events
    come over it: the first over a window 136 to 161, the rest 4 to 6, a
    burst 4.4 to 5.1 on average (an Alpha Hardening item for the first).
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] `tests/manual/after-illustrator-update.md`, the re-test of everything
      that depends on unofficial or fragile behavior
  - *Done 11-29-26*: six steps; a failure narrows `testedHosts` for the
    modules marked `unofficial` (Scroll Boost, Swatch Guard), the only
    ones the host gate holds back, and is a bug to fix for the rest.
  - From: Initial Commit: Testing, Packaging and Docs `->` P17: Integration,
    Performance and the Test Sitting
- [x] `logo.svg`, `favicon.svg` and `DESIGN_LANGUAGE.md`, original marks
      with no Adobe or Microsoft look-alikes (D13)
  - *Done 11-29-26*: the mark is a switch whose knob is a selected anchor
    point with its handle, in the UI's blue; the favicon drops the handle
    to stay clear at 16 px. `DESIGN_LANGUAGE.md` holds the mark's rules,
    the palette, contrast, type and spacing.
  - From: version.control = null
- [x] The icon: an SVG source, the PNG sizes CEP panels take in light and
      dark, and an `.ico` for the installer
  - *Done 11-29-26*: `ui/shared/icons/panel.svg`, one color, made into 23
    and 46 px PNGs at rest and on hover for each brightness, which the
    manifest now gives every Panel; `installer/windows/illustrator-powertoys.ico`,
    16 to 256 px from `favicon.svg`, for setup and the uninstall entry.
    `node tools/make-icons.mjs` makes both through a headless Chrome or
    Edge.
  - From: version.control = null
- [x] The site's other graphics: screenshots for the instructions, taken in
      an Illustrator the agent starts with placeholder documents only, and
      SVG diagrams of the panels and of how the parts connect
  - *Done 11-29-26*: six screenshots in `docs/assets/screens/` (PowerToys
    Settings twice, the Command Palette, the Custom Layers Panel, the end
    marker, Copy Color's menu), of `Untitled-1` documents only, the
    settings folders copied first and put back after; two diagrams in
    `docs/assets/diagrams/` (how the parts connect, the parts of a layers
    row), each opening full size.
  - From: version.control = null
- [x] `docs/_config.yml`, the layout with the grouped side menu, and
      `docs/assets/site.css` in light and dark, with contrast ratios
      recorded
  - *Done 11-29-26*: the menu comes from `docs/_data/menu.yml`; a module's
    quickstart and cheatsheet show under it when it is open; below 900 px
    the menu folds behind a button. The theme follows the system or a
    button (kept in the browser). Every text pair is at least 4.5:1 (the
    table in `DESIGN_LANGUAGE.md`). Checked in a preview at 1280, 600 and
    390 px in both themes; no local Jekyll (no Ruby).
  - From: version.control = null
- [x] `docs/README.md`, `docs/install.md` and `docs/versioning.md`
  - *Done 11-29-26*: `docs/install.md` holds a copy of README's Getting
    Started that `gen-docs.mjs` keeps.
  - From: version.control = null
- [x] All 24 module pages reviewed against `docs/_templates/`
  - *Done 11-29-26*: every page has its template's headings in order; 14
    corrected against `module.json`, the native code and the settings UI
    (labels as the UI shows them, Scroll Boost's speed window, Snapshot
    Saver's two retry cases, the palette's empty box, a real swatch name
    swapped for a placeholder). Fixed in the code to match: **Could not
    start** no longer offers **Try again**, which the core refuses until a
    restart; the palette's Recent commands help. Two code issues for Alpha
    Hardening (the macOS palette shortcut, menu key boxes).
  - From: version.control = null
- [x] `QUICKSTART.md` and `CHEATSHEET.md`
  - *Done 11-29-26*: at the root, copied to `docs/` for the site with their
    links rewritten.
  - From: version.control = null
- [x] `tools/gen-docs.mjs`, with `--check` for missing pages and required
      headings
  - *Done 11-29-26*: also writes both module tables, the site's copies and
    the menu, and checks README opens with Getting Started. 10 Node tests.
  - From: version.control = null
- [x] `tools/check-site.mjs`: every page and internal link answers 200
  - *Done 11-29-26*: `--local` checks every link, image and anchor in the
    Markdown, and passes; with the site's address it crawls the published
    site and each module's page by the address PowerToys Settings opens
    (run in P21). 7 Node tests.
  - From: version.control = null
- [x] `.github/workflows/pages.yml`
  - *Done 11-29-26*: on every push to `main`, or by
    hand: `gen-docs.mjs --check`, the version and the mark copied in, then
    GitHub's Jekyll build and deploy. Its first run, in P21, is the build
    check.
  - From: version.control = null
- [x] Download the Illustrator 2026 SDK from the Adobe Developer Console,
      unpack it, and set `AI_SDK_ROOT` to its folder (needed by P1)
  - For example `setx AI_SDK_ROOT "C:\SDKs\Illustrator 2026 SDK"`, then open
    a new terminal.
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] Add "Desktop development with C++" to Visual Studio 2026, with
      "C++ CMake tools for Windows", or install CMake 3.28 or newer on `PATH`
      (needed by P1)
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] Have a Creative Cloud library holding two colors, a gradient, a
      pattern, a graphic style and a character style (needed by the P4
      sitting)
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] The spike sitting: follow `.claude/spikes/SITTING.md` when P4 stops,
      about 50 minutes, then start the same command again
  - *Done 11-29-26*: driven by the agent at the owner's choice, with the
    owner's Illustrator settings put back afterwards.
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] The test sitting: answer D16 in the decisions file (the agent can
      drive it, as it did P4's), then work through `tests/manual/README.md`
      and start the same command again (needed by P17, before P18)
  - *Done 11-29-26*: run as D16's default (DRIVE): the agent drove it on
    this computer, results in `tests/manual/README.md`.
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] The test sitting: run every module's manual checklist when P17 stops
      and fill the results table, then start the same command again
  - *Done 11-29-26*: by the agent (D16), apart from the rows that need a
    touchpad, a Mac, another language's keyboard or the owner's Creative
    Cloud library.
  - From: Current `->` User Use Only - `TODO` Items for User
- [x] The go-ahead for P21: create the repository and push (D7)
  - *Done 11-29-26*: the owner created `jhauga/illustrator-powertoys`; the
    push comes once the plan is complete, then `githubtask /t release`.
  - From: Current `->` User Use Only - `TODO` Items for User
