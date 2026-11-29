# Spike Sitting

About 50 minutes in Illustrator 2026 on Windows, for the parts of spikes S1,
S2, S4, S5 and S6 that need a person at the mouse. The probes write their
logs to `%LOCALAPPDATA%\illustrator-powertoys\logs\spikes\`; you never need
to open them. Where a step asks you to note something, write it in
[SITTING-notes.md](SITTING-notes.md), next to this file. Most probe items
change nothing you can see; the logs hold the result. If a step does not do
what it says, note what you saw and go on to the next one.

Every probe item is under **Window › PowerToys › Spikes**.

Parts 2, 3 and 4 are numbered steps, and the probes label everything they
record with the step you are on. They cannot see which step that is, so you
tell them, with a menu item:

1. Before you do a step, choose that part's **Next step** item, such as
   **S1: Next step**. Its name says which step it moves to: "S1: Next step
   (3 of 17: Layers panel, docked)" moves to step 3 of 17, the docked
   Layers panel.
2. Then do the step.
3. If you chose **Next step** once too often, choose **Back one step**.

The probes remember the step even when Illustrator restarts.

## Before You Start (5 minutes)

1. The spike build is installed and Illustrator is closed.
2. Start Illustrator the way you normally do.
3. Open **Window › PowerToys › Spikes** and check the probe items are
   there. If **PowerToys** is missing from the Window menu, stop here and
   note it.
4. Save your current workspace, since some steps move panels: **Window ›
   Workspace › New Workspace**, name it `Before Spikes`.
5. Have a Creative Cloud library with two colors, a gradient, a pattern, a
   graphic style, a character style and a small graphic. To make one:
   **Window › Libraries**, create a library named `Spike Library`, then add
   two colors (such as `Brand Blue` and `Brand Orange`), a gradient, a
   pattern swatch, a graphic style, a character style from a text frame, and
   drag in a small shape as a graphic.

## Part 1: S2, Default Shortcuts on Probe Items (5 minutes)

Records: each time a probe item runs, in the S2 log, with the modifier keys
held at that moment, which tells a shortcut from a click.

When the probes loaded, they asked for three default shortcuts. These items
open nothing: no panel, no dialog. **S2: Shortcut probe C** is an item in
the **Edit › Preferences** submenu, not a page of the Preferences dialog.
The only sign that an item ran is a check mark next to it, shown once it has
run since Illustrator started.

| Item | In the menu | Shortcut |
| --- | --- | --- |
| S2: Shortcut probe A | Window › PowerToys › Spikes | Ctrl+Alt+Shift+9 |
| S2: Shortcut probe B | Window › PowerToys › Spikes | Ctrl+Shift+2 |
| S2: Shortcut probe C | Edit › Preferences | Ctrl+Alt+Shift+0 |

1. Open each menu and look, without choosing the items. Note whether each
   item shows its shortcut next to it. None is checked yet.
2. Make a new document (**File › New**, any size), then press each shortcut
   once. Open the menus again and note which of the three are now checked:
   a checked item ran from its shortcut.
3. Open **Edit › Keyboard Shortcuts**, choose **Menu Commands**, and find
   the three items under Window › PowerToys › Spikes and Edit › Preferences.
   Note what the dialog shows for each. Click **Cancel**.
4. If you use a shortcut set of your own: in the same dialog, switch **Set**
   to it, note what it shows for the three items, then click **Cancel** so
   nothing is saved. Press the three shortcuts again.

You press them once more after the restart in Part 2.

## Part 2: S1, the Window Under the Pointer (15 minutes)

Records: for every wheel turn and click, the window under the pointer and
its parent windows: class names, window titles and positions. Nothing about
your document's content beyond window titles.

1. In the document from Part 1, draw a few shapes.
2. Choose **S1: Start logging pointer and wheel**.
3. For each target: choose **S1: Next step**, set up the arrangement, then
   over the target turn the mouse wheel three notches up and three down,
   and click once on an empty part of it.

   | Step | Target | How to set it up |
   | --- | --- | --- |
   | 1 | Canvas, one document | Over the artboard |
   | 2 | Canvas, two documents tiled | **File › New** a second document, **Window › Arrange › Tile**; do it over each |
   | 3 | Layers panel, docked | **Window › Layers**, in the dock; over the layer list |
   | 4 | Layers panel, floating | Drag the Layers tab out of the dock |
   | 5 | Layers panel, from an icon | Put Layers back in the dock, collapse the dock to icons (double-click the dock's top bar), click the Layers icon, then scroll over the panel that opens |
   | 6 | Swatches panel, docked | **Window › Swatches**, in the dock |
   | 7 | Swatches panel, floating | Drag its tab out of the dock |
   | 8 | Libraries panel, docked | **Window › Libraries**, in the dock |
   | 9 | Libraries panel, floating | Drag its tab out of the dock |
   | 10 | Properties panel | **Window › Properties** |
   | 11 | Color panel | **Window › Color** |
   | 12 | PowerToys Settings window | **Edit › Preferences › PowerToys Settings…**; over its module list |
   | 13 | Document Setup dialog | **File › Document Setup**; over its fields; the click can be **Cancel** |
   | 14 | Tools panel | Over the tools |
   | 15 | Layers panel, another workspace | **Window › Workspace › Essentials Classic**, then over Layers |
   | 16 | Canvas, after a restart | Quit Illustrator (no need to save), start it again, choose **S1: Start logging pointer and wheel**, make a new document, then over the canvas |
   | 17 | Layers panel, after a restart | Over Layers |

4. Now, after the restart, press the three Part 1 shortcuts once more, then
   open the menus and note which of the three are checked.
5. Leave S1 logging on for Part 3.

## Part 3: S4, Where Swatches Come From (15 minutes)

Records: for every change to the document's swatches: which were added,
removed or changed (name, kind, global or spot, definition, group), the
notifiers that fired, your last 10 clicks with their windows (from S1),
menu commands run in the 2 seconds before, and the selection's fill and
stroke before and after.

1. **File › New**. Draw a rectangle, an ellipse and a text frame with one
   word in it.
2. Open your library in **Window › Libraries**.
3. Choose **S4: Start logging swatches**. Check S1 logging is still on.
4. For each step: choose **S4: Next step**, then do it. Keep each change.

   | Step | Do this |
   | --- | --- |
   | 1 | Select the rectangle, make the fill active, click a library color |
   | 2 | Select the ellipse, make the stroke active, click the other library color |
   | 3 | Deselect all, drag a library color onto the rectangle |
   | 4 | Select the ellipse, click the library gradient |
   | 5 | Select the rectangle, click the library pattern |
   | 6 | Select the ellipse, click the library graphic style |
   | 7 | Select the text frame, click the library character style |
   | 8 | Drag the library graphic onto the artboard |
   | 9 | Swatches panel: the **New Swatch** button at the bottom; OK |
   | 10 | Swatches panel menu › **New Swatch**; OK |
   | 11 | Drag the fill color from the Color panel into the Swatches panel |
   | 12 | Select the rectangle; Swatches panel menu › **Add Selected Colors** |
   | 13 | Swatches panel menu › **Add Used Colors** |
   | 14 | Draw a small circle, select it, **Object › Pattern › Make**, then **Done** |
   | 15 | Draw a small star and drag it into the Swatches panel |
   | 16 | Swatches panel menu › **Open Swatch Library** › any library; click one of its swatches with nothing selected, or drag it into the Swatches panel |
   | 17 | Swatches panel menu › **Open Swatch Library** › **Other Library**, choose any `.ai` or `.ase` file with swatches, then add one of them |
   | 18 | In a second new document, draw a shape with a global color swatch on it, copy it, come back and paste |
   | 19 | Select everything, **Edit › Edit Colors › Recolor Artwork**, save the colors as a new color group, close the dialog |
   | 20 | **Window › Color Guide**, then its **Save color group to Swatch panel** button |

5. Choose **S4: Stop logging swatches**, then **S1: Stop logging pointer and
   wheel**.
6. **File › Save As**, as `S4-sitting.ai` in `Documents\Illustrator
   PowerToys\Spikes\` (make the folder if it is missing). The agent later
   removes swatches from a copy of this file to check removal is safe for
   the art; your file is not changed.

## Part 4: S5 and S6, Cloud Documents, Recent Files and Odd Moments (10 minutes)

Records: for each copy the probe writes, how long it took and the
document's name and modified state before and after; for each save, whether
the write notifiers fired, and what a marker layer added and removed during
the write did.

1. **S5: Next step**. **File › New**, draw a shape, then **File › Save As**,
   **Save to cloud documents**, named `Spike Cloud Test`. Where cloud
   documents no longer sync, save on your computer instead, as `Spike Local
   Test.ai` in `Documents\Illustrator PowerToys\Spikes\`, and read that name
   wherever a step says `Spike Cloud Test`. The S5 step names still say
   "Cloud document".
2. **S5: Next step**. Draw another shape, then **S5: Write a copy of this
   document**. Note whether the title bar still shows `Spike Cloud Test`
   with its unsaved mark, and whether **File › Open Recent Files** now lists
   a file named `copy-` and a date. Don't open it.
3. **S5: Next step**. **S6: Start the marker in write notifiers**, then
   **File › Save**. Note whether a layer named `IPT S6 marker` shows in the
   Layers panel afterwards, and whether the title still shows unsaved
   changes. Then **S6: Stop the marker in write notifiers**.
4. **S5: Next step**. **S5: Write a copy in 10 seconds**, then at once
   choose the Type tool, click into the text frame (or make one) and keep
   typing for 15 seconds. Press Esc. Note anything odd.
5. **S5: Next step**. **S5: Write a copy in 10 seconds**, then at once open
   **File › Document Setup** and leave it open for 15 seconds. Cancel. Note
   anything odd.
6. **S5: Next step**. Open **Edit › Preferences › File Handling**, note the
   Data Recovery interval, set it to 1 minute, OK. **S6: Start the marker in
   write notifiers**, draw a shape, then wait 90 seconds without doing
   anything. **S6: Stop the marker in write notifiers**. Set the Data
   Recovery interval back to what it was.
7. **S5: Next step**. **S6: Start the marker in write notifiers**, then
   **File › Save a Copy**, saved as `save-a-copy.ai` in
   `Documents\Illustrator PowerToys\Spikes\`. **S6: Stop the marker in write
   notifiers**.
8. Close `Spike Cloud Test` without saving. You can delete it from your
   cloud documents afterwards; the agent cannot reach them.

## Finish

1. **Window › Workspace › Before Spikes**, to put your panels back.
2. Quit Illustrator.
3. Finish [SITTING-notes.md](SITTING-notes.md).
4. Run the same command again. The agent then collects the logs, checks
   swatch removal on a copy of `S4-sitting.ai`, and writes the readout.
