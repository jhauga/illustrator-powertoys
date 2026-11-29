# Spike Sitting Notes

What you saw during [SITTING.md](SITTING.md). Short answers are fine; leave
a line empty when there was nothing to note.

The sitting of 11-29-26 (00:43 to 01:24) was driven by the agent, at the
owner's choice, with injected mouse and keyboard input in an Illustrator it
started itself. Illustrator's settings folder was copied first and put back
afterwards, so panels, workspaces, preferences and Recent Files are as they
were. A first attempt by hand (00:01 to 00:19) stopped in Part 1; its S1 and
S4 events are a false start.

## Part 1: S2 Shortcuts

| Item | Shortcut shown in the menu? | Checked after pressing it? | Keyboard Shortcuts dialog shows | Your own set shows | Checked after the restart? |
| --- | --- | --- | --- | --- | --- |
| A (submenu, Ctrl+Alt+Shift+9) | Yes, Alt+Shift+Ctrl+9 | Yes | Illustrator Defaults: Alt+Shift+Ctrl+9, symbol 9 | The same (it is the active set) | Yes |
| B (submenu, Ctrl+Shift+2) | Yes, Shift+Ctrl+2 | Yes | Illustrator Defaults: Shift+Ctrl+2, symbol 2 | The same | Yes |
| C (Edit › Preferences, Ctrl+Alt+Shift+0) | Yes, Alt+Shift+Ctrl+0 | Yes | Illustrator Defaults: Alt+Shift+Ctrl+0, symbol 0 | The same | Yes |

Each press logged the modifiers held (`held`), so all three ran from their
keys, before and after the restart. The dialog's search for "probe" lists
them under Edit › Preferences and Window › PowerToys › Spikes.

## Part 2: S1 Targets

Anything that did not go as described (a panel that would not float or
collapse, a step skipped):

- All 17 targets done. Over the CEP windows (Libraries docked and floating,
  the PowerToys Settings window) no wheel event was logged, only the click
  (`Chrome_RenderWidgetHostHWND`), though the panels did scroll.
- Step 5: a double-click on the dock's top bar collapsed it to icons; it
  came back with the double-arrow button, not with another double-click.
- Step 13: the Document Setup events were written after the dialog closed
  (no idle time in a modal dialog); their targets are inside `#32770
  "Document Setup"`.
- The wheel was turned in notches of 120. A high-resolution wheel or a
  touchpad, with smaller steps, was not tried.

## Part 3: S4 Swatches

Steps that did nothing, added nothing, or behaved differently:

- 1 and 2: the library colors went onto the fill and the stroke as plain
  RGB colors; no swatch was added.
- 3 and 8: dragging out of the Libraries panel did not work with injected
  input. The panel held the drag until the next click, then placed the
  library pattern as an image ("Patterns 1") and once the library graphic
  (a linked "graphic"), never the dragged color. The swatch-list notifiers
  fired with nothing added.
- 4: the first click selected one of those images; redone with the ellipse
  selected; the gradient was added as "Gradients 1".
- 5: the library pattern was added as "Patterns 1" and fills the rectangle.
- 6: skipped. The library has no graphic style; Illustrator would not save
  one to it.
- 7: the character style was applied (Reem Kufi, 30 pt); no swatch.
- 9 and 10: global "R=0 G=0 B=0 1", then "R=0 G=0 B=0 1 copy 2".
- 11: the Color panel was floated to see both panels; the drop added
  "R=20 G=200 B=120 1", not global, in the Grays group where it landed.
- 12: Add Selected Colors added nothing (the pattern and black were already
  swatches). The item reads Add Used Colors when nothing is selected.
- 13: Add Used Colors added three, among them "Gradients 2", and changed
  others.
- 14: "New Pattern". The first Done click missed, a star drawn inside
  pattern editing was undone, and Done came after Next step to 15.
- 15: "New Pattern Swatch 1".
- 16: clicking an Earthtone swatch with nothing selected added none;
  dragging it added "C=20 M=85 Y=100 K=55".
- 17: Other Library with `build/spikes/fixtures/small.ai`; dragging added
  the gradient "Orchid 2".
- 18: the paste added "Paste Global" (Untitled-1 went from 78 to 79). The
  probe keeps one swatch list, not one per document, so the events right
  after switching documents list the other document's swatches as added.
- 19: the Recolor folder icon opens a menu. Save All Colors, already
  checked, saved nothing; on a second opening Save Prominent Colors saved
  "Swatch Group 1" (6).
- 20: the Color Guide's button saved "Artwork colors" (5).
- Saved as `S4-sitting-agent.ai`: an `S4-sitting.ai` was already there (a
  copy of the owner's own test file) and was left alone.

## Part 4: S5 and S6

| Step | Question | Answer |
| --- | --- | --- |
| 2 | Title still `Spike Cloud Test`, still unsaved? | Cloud documents skipped (below); the local `Spike Local Test.ai` kept its title and its unsaved mark |
| 2 | Open Recent Files lists a `copy-` file? | Yes, first in the list: `copy-20261129-011825.ai` |
| 3 | `IPT S6 marker` layer shown after saving? | No |
| 3 | Title still shows unsaved changes after saving? | No, saved. But the file has no marker layer: the edit made in the write notifier did not reach it, while it did for Save a Copy (step 7). Save in Background is on, the likely cause, not yet confirmed |
| 4 | Anything odd while typing? | Nothing. The copy was written 10 s in (339 ms) and every typed character landed |
| 5 | Anything odd with Document Setup open? | The copy waited for the dialog: armed at 01:19:52, written at 01:20:10 as it closed |
| 6 | Your Data Recovery interval before (set back afterwards) | 30 seconds, already under a minute, so left as it was. Recovery saved at 01:21:22 (the `.aid` database in DataRecovery) and no write notifier fired |
| 7 | Save a Copy worked? | Yes. `save-a-copy.ai` holds the `IPT S6 marker` layer; the document stayed unsaved |

## Anything Else

- Cloud documents were left out: the owner reports them deprecated for
  sync, with libraries as the cloud path. Part 4 used a document saved in
  `Documents\Illustrator PowerToys\Spikes\`.
- The owner works in a keyboard shortcut set of their own; Save a Copy has
  no shortcut in it, so it was chosen from the File menu.
