# Layers Bottom Cue

In a long Layers panel, the last layer looks like any other, and it is easy
to scroll past it or to miss that a layer is the bottom one. Layers Bottom
Cue makes the bottom obvious, with an end marker layer under the last layer
or a color on the bottom layer. Also as a
[quickstart](layers-bottom-cue_quickstart.md) and a
[cheatsheet](layers-bottom-cue_cheatsheet.md).

![The native Layers panel with the end marker under the last layer, hidden and locked](assets/screens/layers-bottom-cue.png)

## What It Does

In end marker mode (**An end marker layer**, the default), every document
gets one extra layer at the bottom of the Layers panel, named
`▁▁▁▁▁ end ▁▁▁▁▁`. It is empty, hidden, locked and not printing, so it never
shows in the artwork, and it stays at the bottom whatever you move, paste or
delete.

In highlight mode (**A color on the bottom layer**), there is no extra
layer: the bottom layer's own color in the Layers panel (the one Layer
Options sets) becomes a strong highlight, `#FF00FF` by default. When another
layer becomes the bottom one, the highlight moves and the old bottom layer
gets its own color back.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Layers Bottom Cue** in the list.
3. Switch it on, and pick the mode.

Layers Bottom Cue starts off, because it adds a layer to your documents or
changes a layer's color.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Show the bottom with | An end marker layer | An end marker layer, A color on the bottom layer | The mode |
| Marker name | `▁▁▁▁▁ end ▁▁▁▁▁` | Up to 64 characters | The marker's name in the Layers panel |
| Leave the marker out of saved files | On | On, Off | Takes the marker out while a file is written (see below) |
| Highlight color | `#FF00FF` | Any color | The bottom layer's color in highlight mode |
| Save files with the layer's own color | On | On, Off | Puts the layer's own color back while a file is written |

The page shows only the settings of the chosen mode: **Marker name** and
**Leave the marker out of saved files** with An end marker layer,
**Highlight color** and **Save files with the layer's own color** with A
color on the bottom layer.

## How It Works

**The marker** is found by a tag in its layer, not by its name, so renaming
it does not break anything and a layer of yours that happens to share the
name is never touched. If you show, unlock or rename it, it is put back as
it was; if two documents merge and bring two markers, the bottom one stays.

**Never the current layer.** New art goes into the current layer, so the
marker never stays current: if it becomes current, the layer above it is
made current instead. If the marker would be the only layer left, a
`Layer 1` is made above it first, since a document whose only layer is
locked and hidden cannot be drawn in.

**Art in the marker.** If art ends up in the marker anyway (a paste with
Paste Remembers Layers, say), the marker becomes an ordinary, visible layer
of yours and a new marker is made under it.

**Undo.** A repair after you move or delete layers joins your own step, so
one Ctrl+Z takes back both. While you undo and redo, the module waits, so it
never fights your Ctrl+Z. Making the marker when a document opens is not an
undo step, and it leaves a document that was not changed unchanged.

**Saving.** With **Leave the marker out of saved files** on, the marker is
taken out while a file is written and put back right after, and the
document still shows as saved. That works for Save As, Save a Copy, saves
from scripts and Snapshot Saver's copies. A plain Save with **Save in
Background** on (Illustrator's default) writes the document as it was a
moment before, so the marker can end up in that file. When such a file opens
while Layers Bottom Cue is off, PowerToys removes the marker, without
marking the document as changed. The highlight color is handled the same
way.

**Switching modes or switching off** takes the marker out of the front
document, or gives its bottom layer its own color back, at once. Every other
open document is cleaned the next time you bring it forward.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| None | | The module works on its own while it is on |

## Edge Cases and Limits

- Scripts that read the last layer, such as `layers[layers.length - 1]`,
  get the marker. Turn the module off while such a script runs, or have it
  skip a layer named like the marker.
- The Layers panel's layer count includes the marker.
- In isolation mode nothing is changed until you leave it.
- Only top-level layers count; sublayers are left alone.
- Documents with hundreds of top-level layers are fine: only the top level
  is read after each change.
- Pasting with Paste Remembers Layers can bring a layer named like the
  marker but without its tag; it stays an ordinary layer.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| No marker appears | The module is off, or the document is in isolation mode | Switch it on; leave isolation mode |
| A file opened elsewhere has the marker | It was saved with Save in Background on | Open it with Illustrator PowerToys installed, or delete the layer |
| A script picks the marker as the last layer | The marker is a real layer | Switch the module off while the script runs |
| The highlight stays on a layer after the module is off | That document has not come forward since | Bring it forward once |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

The module behaves the same on both systems. macOS has not been tested yet;
until it is, treat it as a preview.
