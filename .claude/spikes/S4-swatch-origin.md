# S4: Swatch Origin Detection

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. A rule with
no false positives on the deliberate list catches both library actions that
add a swatch; removal is safe for every kind. Because the Libraries panel
itself cannot be identified (S1), `action` defaults to `quarantine`.

## Question

What tells a swatch added as a side effect of applying a CC Library item
from one the person added on purpose? And is removing each kind safe for
the art?

## Method

1. The probe logs, for every swatch list change: the notifier, the diff
   (name, kind, global or spot, definition, group), the last 10 pointer
   events with their windows (S1), menu commands of the last 2 s, and the
   selection's paint.
2. The sitting of 11-29-26 (`SITTING.md`, Part 3), driven by the agent with
   injected input, went through 20 steps with the owner's library (two
   colors, a gradient, a pattern, a character style, a graphic; it has no
   graphic style, which Illustrator would not save to it).
3. `drivers/S4-removal.ps1` removed, on a fresh copy each time, every swatch
   of the sitting's document that a new document does not have (85), once
   keeping and once deleting the definition, and compared PNG exports of the
   art before, after, and after saving and reopening. An earlier scripted
   run did the same with a fixture of global, spot, gradient and pattern
   swatches.

## Data

### What each action added

| Step | Action | Added | Last click before, and how long |
| --- | --- | --- | --- |
| 1, 2 | Library color clicked, fill, then stroke | nothing: applied as plain RGB | |
| 3 | Library color dragged onto an object | not tested: injected drags out of the panel are held until the next click | |
| 4 | Library gradient applied | `Gradients 1` (gradient), the selection's fill | CEP panel in a dock, 435 ms |
| 5 | Library pattern applied | `Patterns 1` (pattern), the selection's fill | CEP panel in a dock, 409 ms |
| 6 | Library graphic style | not tested (none in the library) | |
| 7 | Library character style | nothing | |
| 8 | Library graphic placed | nothing (the swatch list notifiers fired with no change) | |
| 9 | New Swatch button | a global, the selection's fill | native panel, 9.0 s |
| 10 | Panel menu, New Swatch | a global, the selection's fill | menu, 3.6 s |
| 11 | Color panel fill dragged into Swatches | a process color, into the group it landed in | native panel, 2.0 s |
| 12 | Add Selected Colors | nothing (already there) | |
| 13 | Add Used Colors | three, among them `Gradients 2` | menu, 156 ms |
| 14 | Object › Pattern › Make | `New Pattern` | menu, 181 ms |
| 15 | Art dragged into Swatches | `New Pattern Swatch 1` | canvas, 1.9 s |
| 16 | Swatch library: click, then drag | the click added nothing; the drag added one | native panel, 2.0 s |
| 17 | Other Library (a document), drag | `Orchid 2` (gradient) | native panel, 2.0 s |
| 18 | Paste from another document | its global (`Paste Global`); the Paste command logged 192 ms before | native panel, 23 s |
| 19 | Recolor Artwork, save colors | a color group of six | Recolor window, 298 ms |
| 20 | Color Guide, save group | a color group of five | native panel |

- No swatch carries a mark of its origin: library swatches are named like
  the library's sections (`Gradients 1`, `Patterns 1`) and pattern swatches
  of every origin share the same two dictionary keys.
- Small delays come with deliberate actions too (156 ms after a menu), so
  timing alone does not separate them; the window of the last click does.
- The probe keeps one swatch list for every document, so the events right
  after a document switch list the other document's swatches as added.

### Removal

| Run | Swatches | Removals | Art changed after removal | After save and reopen |
| --- | --- | --- | --- | --- |
| Scripted fixture | global, spot, gradient | 2 each | none | none |
| Sitting's document | 85: 11 global, 62 process, 7 gradient, 5 pattern | 170 | none | none |

- A gradient swatch's removal removes the gradient definition; the art keeps
  its gradient.
- A pattern swatch in use (`Patterns 1` on the rectangle) keeps its pattern
  definition after removal, with or without the delete flag; an unused
  pattern's definition goes with its swatch.
- A global's removal leaves art with the same values, unlinked.

## Answer

The rule, first match wins:

1. Allowlisted name or protected group: keep.
2. A new swatch counts as a library side effect when the last pointer-down
   before it was in a `cepPanel` (S1) that is not one of ours, within
   `originWindowMs`, with no menu command in between, and the swatch is
   the selection's fill or stroke afterwards.
3. Anything else: keep.

On the sitting's data it flags both library adds and none of the eleven
deliberate ones. Removal is safe for the art for every kind. Two library
actions are untested (a dragged color, a graphic style), and the CEP-panel
signal also covers other extensions' panels.

## Design Changed

- Swatch Guard (`docs/swatch-guard.md`): the classifier above replaces the
  planned one. The deliberate signals by panel (Swatches, Color Guide, Recolor)
  cannot be seen (S1) and are not needed: everything not flagged is kept.
  Library colors clicked onto art add no swatch in 30.8.2, so `guardColors`
  matters only for other paths (a dragged color, a future Illustrator). The
  baseline and the diff are kept per document. `originWindowMs` stays 1500.
- Pattern removal is safe: the pattern stays defined while in use, so the
  "move to quarantine instead" rule for patterns is not needed.

## Fallback

From S1, not S4: since the Libraries panel cannot be identified, `action`
defaults to `quarantine` (moved into the `Swatch Guard` group), with
`remove` (D5) as the other choice.

## Found Later

11-29-26, from the owner's recording `.support/swatch-guard-init-issue.gif`:
step 16 clicked a swatch library's swatch with nothing selected. With a
shape selected, every click in a swatch library's panel (a pattern library
in the recording) paints the shape and adds the swatch to the document, and
rule 2 kept them all, since the click is in a native panel. The probe's
`openSwatchLibraries` count came back -1 throughout, so the sitting has no
data on which libraries were open.

The rule gains a second panel: a native panel's click counts when a swatch
library open in a panel (`AISwatchLibrariesSuite::NthLibraryIsOpen`) holds a
swatch of the new one's name and kind, and some art is selected; the other
conditions are unchanged. Name and kind, not the definition: step 16's
library color is CMYK and its document swatch RGB. The selection condition
keeps step 16's drag, which came with nothing selected, however quick.

Checked the same day in 30.8.2 by the agent at the desk, on the
`1.0.0-alpha.0.0.1` release build (Swatch Guard's checklist, rows 20 to
26): `AISwatchLibrariesSuite` is handed over (and in 31.0.0), and lists the
library in the front tab of its panel. Dither patterns and a Metallic
gradient, clicked with a shape selected, were each flagged 0.3 to 0.4 s
after the click; an Earthtone color painted the shape and added no swatch,
as a CC Library's color does. A quick drag into the Swatches panel with
nothing selected, Add to Swatches from the library's menu, and an
Alt-click on New Swatch with Earthtone open were all kept.
