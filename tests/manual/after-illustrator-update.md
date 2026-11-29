# After Every Illustrator Update

A short re-test of what PowerToys builds on that Adobe does not promise to
keep: the input hook and the window classes behind it, the signal Swatch
Guard reads a library apply from, Illustrator's menu commands, and the save
notifiers. Run it on Windows (and on macOS when a Mac is at hand) after each
Illustrator update, before telling anyone the new version works.

## Steps

1. **Install and load.** Install the current build into the updated
   Illustrator and run [`suite-check.jsx`](suite-check.jsx) from **File >
   Scripts > Other Script…**: PowerToys loads, and every suite is handed
   over.
2. **The integration suite.** Run `tools\integration\run.ps1` on a test
   build. Every scenario passes, or each failure is written down below.
3. **Scroll Boost and the window classes.** Rows 1 to 5, 11, 12 and 14 of
   [Scroll Boost's checklist](../../modules/scroll-boost/tests/manual.md):
   boosted where it should be, plain everywhere else. If a panel, a dialog
   or the canvas is treated as the wrong kind of window, run the window
   probe again (part 2 of `.claude/spikes/SITTING.md`, with a spikes
   build) and update `core/platform/window-classes.json`.
4. **Swatch Guard's library signal.** Rows 1 to 7 of
   [Swatch Guard's checklist](../../modules/swatch-guard/tests/manual.md),
   with a real Creative Cloud library: library applies cleaned, deliberate
   additions kept.
5. **Menu commands.** In the Command Palette, search for a few commands from
   each Illustrator menu and run them: Select > All, View > Rulers > Show
   Rulers, Object > Group, Window > Layers. A command that no longer runs,
   or a new one missing, means the command list is rebuilt from the new
   SDK's `AIMenuCommandString.h` (the module's `module.cmake` does it at
   build time).
6. **Save notifiers.** Rows 8 to 10 of
   [Layers Bottom Cue's checklist](../../modules/layers-bottom-cue/tests/manual.md)
   and rows 1, 2 and 5 of
   [Snapshot Saver's](../../modules/snapshot-saver/tests/manual.md): no
   marker in saved files, documents keep their name and unsaved state.

## When Something Fails

For Scroll Boost and Swatch Guard, the modules marked `unofficial`: leave
the new version out of the module's `testedHosts` in its `module.json`
until it is fixed, narrowing `30.x` to the versions that pass, such as
`30.8.x`. The core's host gate then keeps that module off on the
new version, with a message saying why, unless a person turns on General >
Advanced > Run unofficial modules on Illustrator versions they were not
tested with, or confirms it for that module.

For the other modules, which use only what the SDK documents, a failure is
a bug: fix it, and note it in `CHANGELOG.md`.

## Results

| Date | Illustrator | System | Step | Result | Notes |
| --- | --- | --- | --- | --- | --- |
