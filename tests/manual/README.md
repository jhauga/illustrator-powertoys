# Manual Checklists

What the integration scenarios cannot reach is checked by hand from these
lists: a real mouse, keyboard and trackpad, how things look, Creative Cloud
libraries, and the native panels side by side with ours. Each build that is
released gets one run of every list, at a test sitting, and its results go
in the table at the end of this page.

## The Lists

| List | File | Rows | Also checked by the scenarios | Needs |
| --- | --- | --- | --- | --- |
| PowerToys Settings | [`powertoys-settings.md`](powertoys-settings.md) | 30 | Rows naming a scenario | A test build, for the Template module |
| Color Copy | [`modules/color-copy/tests/manual.md`](../../modules/color-copy/tests/manual.md) | 17 | 13 | An RGB and a CMYK document |
| Command Palette | [`modules/command-palette/tests/manual.md`](../../modules/command-palette/tests/manual.md) | 15 | 6 | |
| Snapshot Saver | [`modules/snapshot-saver/tests/manual.md`](../../modules/snapshot-saver/tests/manual.md) | 15 | 6 | A saved document; a few minutes of waiting |
| Layers Bottom Cue | [`modules/layers-bottom-cue/tests/manual.md`](../../modules/layers-bottom-cue/tests/manual.md) | 16 | 7 | Snapshot Saver, for row 10 |
| Custom Layers Panel | [`modules/custom-layers-panel/tests/manual.md`](../../modules/custom-layers-panel/tests/manual.md) | 70 | 47 | `tools/integration/fixtures/make-large-doc.jsx` |
| Scroll Boost | [`modules/scroll-boost/tests/manual.md`](../../modules/scroll-boost/tests/manual.md) | 16 | 5 | A mouse wheel, and a trackpad if there is one |
| Swatch Guard | [`modules/swatch-guard/tests/manual.md`](../../modules/swatch-guard/tests/manual.md) | 19 | 8 | A Creative Cloud library with a color, a gradient and a pattern |
| Template | [`modules/_template/tests/manual.md`](../../modules/_template/tests/manual.md) | 6 | | A test build |

Rows marked "auto", or naming a scenario, were checked by the integration
run of the same build. Run them by hand only when that run could not, or
to see them for yourself: the rest are the ones that need a person.

## Before a Sitting

1. Quit Illustrator.
2. Copy `%APPDATA%\illustrator-powertoys\` (on macOS,
   `~/Library/Application Support/illustrator-powertoys/`) somewhere safe,
   so your own settings can be put back afterwards.
3. Install the build to test. For a test build, from the repository:
   `tools\dev-install.ps1 -Preset win-x64-test`. A test build has the
   Template module and the test hooks the lists and `wheel-cost.jsx` use.
4. Run the integration suite on it, `tools\integration\run.ps1`, so the
   "auto" rows have their results.
5. Start Illustrator, sign in to Creative Cloud for Swatch Guard's library,
   and keep a few minutes free for Snapshot Saver's waits.

## Running a List

- Take the lists in the order of the table: each one's setup is ready for
  the next.
- Work top to bottom: do the Step, then compare what happens with Expected.
- Record pass, fail or not run in the results table below, one row per
  list, rather than in the lists themselves; give every fail a line under
  Failures saying what happened instead.
- After a fail, go on with the rest; fixes come after the sitting.
- When every list is done, put your settings folder back, quit Illustrator,
  and hand the results back so the failures are fixed before packaging.

## Also at the Sitting

- **The input hook's time with Illustrator in front.** With a test build,
  Scroll Boost on and Illustrator in front, turn the wheel over the canvas
  and over a panel for a few seconds, then run
  [`wheel-cost.jsx`](wheel-cost.jsx) from **File > Scripts > Other
  Script…**. It shows the average and the longest time the hook took for a
  wheel event; the budget is 50 microseconds.
- **Illustrator 2027 (31.x).** Tried 11-29-26 with the
  `1.0.0-alpha.0.0.0` release build, installed by hand: it loads and works;
  `1.0.0-alpha.0.0.1` passed the suite check there the same day. To run it
  again, install the build there (the zip's `install.cmd` does it), start
  Illustrator 2027, and run
  [`suite-check.jsx`](suite-check.jsx) from **File > Scripts > Other
  Script…**: it says whether PowerToys loaded and whether every suite its
  core and modules use was handed over.

## Results

One row per list per build. Build: the version, and the commit it was
built from.

| Build | Date | System | Illustrator | List | Pass | Fail | Not run | By |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | PowerToys Settings | 30 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Color Copy | 17 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Command Palette | 15 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Snapshot Saver | 15 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Layers Bottom Cue | 16 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Custom Layers Panel | 70 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Scroll Boost | 13 | 0 | 3 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Swatch Guard | 14 | 0 | 5 | agent, driving the desktop |
| 1.0.0-alpha.0.0.0 | 11-29-26 | Windows 11 | 30.8.2 | Template | 6 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.1 | 11-29-26 | Windows 11 | 30.8.2 | Swatch Guard, rows 20 to 26 | 7 | 0 | 0 | agent, driving the desktop |
| 1.0.0-alpha.0.0.1 | 11-29-26 | Windows 11 | 31.0.0 | `suite-check.jsx`, every suite | 29 | 0 | 0 | agent |

The `1.0.0-alpha.0.0.1` rows ran on that version's release build,
installed by its zip's `install.cmd`, before one change: a slow drag's
reason now reads `tooLate` rather than `notInLibrary`. What is kept and
what moves did not change.

The sitting of 11-29-26 began on the build of commit `1dfd5c6`. Each fail
it found was fixed during the sitting and its row run again on the fixed
build, which is the one these results and their commit describe; the
Failures table keeps what happened. Rows marked "auto" count as their
integration scenarios' results on the same build.

Not run: Scroll Boost 9 (no touchpad here: 30-unit wheel steps, as a
precision touchpad sends, were boosted with none lost), 10 and 16 (macOS
only); Swatch Guard 3, 4, 5, 16 and the library half of 18 (they apply
items from a Creative Cloud library, and are left for a person to run). Custom
Layers Panel 36 was run with accents, not with another language's
keyboard.

macOS rows wait for a Mac: the initial commit ships checked
on Windows, with macOS marked unverified.

### Failures

| Build | List | Row | What happened |
| --- | --- | --- | --- |
| 1.0.0-alpha.0.0.0 | PowerToys Settings | 6 | Tab with a real keyboard went from text box to text box only, and round again: CEP gives Tab to Illustrator, and no switch, radio button or button was reached. Fixed: the window asks CEP for Tab and Shift+Tab, and Tab reaches every control in order |
| 1.0.0-alpha.0.0.0 | Command Palette | 1 | After the first opening, the palette came back with no keyboard: typing went nowhere. The first opening hid itself within a second and left the keyboard on the hidden window. Fixed: the core gives the page the keyboard when it shows the palette, and the page hides only on a blur it does not get back |
| 1.0.0-alpha.0.0.0 | Snapshot Saver | 13 | With the folder on a drive that does not exist, the page warned as it should, but the module tried again and logged an error every second. Fixed: a failed write waits an interval |
| 1.0.0-alpha.0.0.0 | Scroll Boost | 15 | Passed as written, but the warning stayed after the setting was turned back on, and none came when the setting was turned off with the module on. Fixed for Scroll Boost and Swatch Guard: the page follows the hook every second |
| 1.0.0-alpha.0.0.0 | Swatch Guard | 14 | PowerToys Settings opened on Swatch Guard with the right list, but below the settings, out of view. Fixed: Clean Now… brings the list into view |
| 1.0.0-alpha.0.0.0 | Swatch Guard | 15 | With two swatches alike in every way (a script made them), both checked, only one moved. Fixed: each is moved once |
| 1.0.0-alpha.0.0.0 | Custom Layers Panel | 27 | A double-click with a real mouse never started a rename: the first click selects the row and the redraw replaces it, so the browser sends no double-click. Fixed: the second click starts the rename |
| 1.0.0-alpha.0.0.0 | Custom Layers Panel | 32 | Clicking another row's eye while renaming saved the name, but the eye did not change. Fixed: the eye and lock act as the button goes down, as in the native panel |

### The Input Hook With Illustrator in Front

`wheel-cost.jsx` at the sitting, Scroll Boost on, the wheel turned over the
canvas and two panels: the first wheel event over a window took 136 to 161
microseconds (finding which window it is), and every later one 4 to 6, a
burst averaging 4.4 to 5.1. Before the fixed build took the wheel message's
own window, events more than a quarter of a second apart each took 44 to
360 microseconds.
