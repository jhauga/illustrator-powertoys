# Custom Layers Panel

Illustrator's Layers panel cannot be tuned: its rows are a fixed height, the
last layer sits against the panel's bottom edge, and a layer with thousands
of objects is slow to open and scroll. The Custom Layers Panel is a Layers
panel of PowerToys' own that you can dock beside the native one, with your
own row height, room after the last row, a mark where the list ends, and
smooth scrolling through large documents. Also as a
[quickstart](custom-layers-panel_quickstart.md) and a
[cheatsheet](custom-layers-panel_cheatsheet.md).

![The Custom Layers Panel: Type, Artwork open with a group and a selected circle, Background, and the end of layers](assets/screens/custom-layers-panel.png)

[![The parts of a row: eye, lock, arrow, layer color, kind and name; marks for selected, partly selected and the current layer; the end rule](assets/diagrams/custom-layers-panel.svg)](assets/diagrams/custom-layers-panel.svg)

You can select, show and hide, lock and unlock, rename and drag rows
here, and what you do in the native panel or on the canvas shows here too.

## What It Does

Open `Untitled-1.ai` and choose **Window > PowerToys > Layers (PowerToys)**.
The panel lists the document's layers, top first, each with its color, the
eye for a visible layer and the lock for a locked one. Click the arrow
beside a layer to open it: its sublayers, groups, paths and text come under
it, top first, each with an icon for its kind. Rename a layer in the native
Layers panel and the new name shows here too.

Click a row's eye to hide it and again to show it, and click the space
beside the eye to lock it. Alt-click (Option-click on macOS) an eye to hide
every other row beside it, and again to show them all; Alt-click a lock to
lock all the others. Double-click a name to rename it: Enter saves, Esc
leaves it as it was. Each of these is one step in **Edit > Undo**, named
for what it did, such as **Undo PowerToys: Hide Others**.

Click a row to select its object on the canvas; click a layer's row to
select everything on that layer and make it the current layer. Select
something on the canvas and its row is marked here, with a smaller mark on
the layer or group that holds it.

Drag a row to move it: a line shows where it will go, above or below
another row, or a box when it will go into a layer or group. Drag a
selected row and every selected row moves with it, in the same order.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Custom Layers Panel** in the list.
3. Switch it on.

It starts on: it changes nothing in documents on its own, only what you
change in the panel. Open the panel itself from **Window > PowerToys >
Layers (PowerToys)** or **Window > Extensions > Layers (PowerToys)**, and
dock it where you like.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Row height | 24 px | 16 to 48 px | How tall each row is |
| Room after the last row | 120 px | 0 to 1000 px | Empty space to scroll into after the last row |
| Mark the end of the list | On | On, Off | A labeled rule after the last row |
| Indent per level | 16 px | 8 to 32 px | How far each level of nesting moves right |
| Show objects, not only layers | On | On, Off | Off lists layers and sublayers only |
| Show layers PowerToys adds | Off | On, Off | Such as Layers Bottom Cue's end marker |
| Follow and change the selection | On | On, Off | Clicking a row selects its objects, and the canvas's selection shows here |
| Scroll speed | 1 x | 0.5 to 5 x | The panel's own scroll speed |
| Rows sent at a time (Advanced) | 500 | 50 to 2000 | How many children of an opened row come at once |

Row height, room after the last row, the end mark, the indent and the
scroll speed apply as you change them.

## How It Works

PowerToys reads the document's layers and the objects in each layer you
open, and the panel draws only the rows in view. A layer with thousands of
objects opens to its first 500 rows, with a **Show more** row for the next
500. When the document changes, from the native panel, the canvas or a
script, PowerToys reads again what the panel shows and sends only what
changed. Switching documents loads the other document's layers.

| Row | Shown as |
| --- | --- |
| A layer or sublayer | Its color, then its name in bold for a top-level layer |
| A hidden row | Its name in a lighter color, and the eye crossed out |
| A row in a hidden layer or group | Its name in a lighter color, and its eye faint |
| A locked row | The lock |
| A row in a locked layer or group | A faint lock |
| A non-printing layer | Its name in italics |
| A template layer | Its name dimmed and in italics |
| A clipping path | Its name underlined |
| A compound path or a symbol | No arrow: its parts are not listed, as in the native panel |
| A selected row | A tinted row, and a square in its layer's color at the right |
| A layer or group holding something selected | A small square at the right |
| The current layer | A small triangle at the right edge |

The panel changes the document only when you click an eye or a lock,
rename a row or drag one, and each change is one undo step. Selecting is
no undo step, as on the canvas. Alt-click works on the rows under the
same parent, as the native panel does: for a layer, the other
layers; for an object, the other objects in its layer or group, including
those past a **Show more** row.

## Editing Rows

| To | Do this |
| --- | --- |
| Hide or show a row | Click its eye |
| Lock or unlock a row | Click the space beside its eye |
| Hide all the others, or show them all again | Alt-click an eye (Option-click on macOS) |
| Lock all the others, or unlock them all again | Alt-click a lock (Option-click on macOS) |
| Rename a row | Double-click its name, type, then press Enter |
| Leave a name as it was | Press Esc while renaming |
| Give an object its default name again | Clear its name, then press Enter |
| Take back any of these | **Edit > Undo** |

A layer always keeps a name: clearing it and pressing Enter leaves the old
one. Clicking elsewhere while renaming saves the name, as in the native
panel.

## Selecting

| To | Do this |
| --- | --- |
| Select a row's object | Click the row |
| Select everything on a layer, and make it current | Click the layer's row |
| Add a row, or take one away | Ctrl-click it (Cmd-click on macOS) |
| Select every row from the last one clicked | Shift-click |
| Add those rows to the selection | Ctrl-Shift-click (Cmd-Shift-click on macOS) |

A hidden or locked row, or one in a hidden or locked layer or group, cannot
be selected, as in the native panel: the selection stays as it was, and a
note at the panel's foot says why. When you select on the canvas, the panel
scrolls to the first row marked, unless one is in view already; it does not
open closed layers, whose rows show the smaller mark instead. With **Follow
and change the selection** off, the panel neither shows the selection nor
changes it.

## Moving Rows

| To | Do this |
| --- | --- |
| Move a row above or below another | Drag it to the upper or lower edge of that row |
| Move a row into a layer or group, at its top | Drag it to the middle of that row |
| Move several rows | Select them, then drag one of them |
| Move a layer into another layer | Drag it to the middle of that layer: it becomes a sublayer |
| Reach rows out of view | Hold the drag near the panel's top or bottom edge |
| Change your mind | Press Esc before letting go |
| Take a move back | **Edit > Undo**: one step for the whole drop |

A drop the native panel would refuse is refused here too, with a red line
or box while you drag and a note when you let go:

- Objects go inside a layer, so they cannot go between top-level layers.
- A layer cannot go inside a group.
- Nothing goes into a compound path or a symbol.
- Nothing goes into a locked layer or group, or out of one.
- A clipping path stays at the top of its group. Rows dropped into a
  clipping group go under its clipping path.
- A row cannot go inside itself.
- A layer PowerToys adds for itself stays where its module keeps it. If you
  drop a layer under Layers Bottom Cue's end marker, Bottom Cue puts the
  marker back last, in the same undo step.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Window > PowerToys > Layers (PowerToys) | None | Opens the panel |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**.

## Edge Cases and Limits

- With no document open, the panel says so; it loads the layers as soon as
  one opens.
- With the module off, the panel says so and offers to open its settings.
- If the panel opens while Illustrator is still starting, it waits up to ten
  seconds for PowerToys and then says so.
- Scroll Boost does not speed this panel up: HTML panels are out of its
  reach. Use **Scroll speed** instead.
- Isolation mode is not shown yet: the panel lists the whole document.
- A layer PowerToys adds for itself, shown with **Show layers PowerToys
  adds**, cannot be hidden, locked or renamed here: its module keeps it as
  it is. Alt-click leaves it alone too.
- Dragging down the eye or lock column to change several rows at once is
  not in this version: Alt-click, or click each row.
- Only the rows the panel holds are marked as selected: in a layer with
  thousands of objects, those past a **Show more** row are marked once they
  are shown.
- Dragging moves only the selected rows the panel shows; selected objects
  in closed layers stay where they are.
- A very large change, such as a script adding hundreds of layers, makes the
  panel load the layers again rather than apply the change row by row. What
  you had open closes.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| The panel says the module is off | Custom Layers Panel is switched off | Press Open its settings and switch it on |
| A layer is missing | It is one PowerToys adds, such as an end marker | Turn on Show layers PowerToys adds |
| A layer's eye and lock do nothing | It is a layer PowerToys adds, kept by its module | Change it in that module's settings |
| Clicking a row selects nothing | The row is hidden or locked, or Follow and change the selection is off | Show or unlock it, or turn the setting on |
| A drop is refused | The native panel would refuse it too | The note at the panel's foot says why |
| A row goes back after a click, with a note at the panel's foot | Illustrator refused the change | The note says why; try it in the native panel |
| Only layers are listed | Show objects, not only layers is off | Turn it on |
| The panel says PowerToys is not answering | The plug-in is not installed or did not start | See the install guide, then reopen the panel |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

The panel is the same on both. On macOS it is written but has not been tried
on a Mac yet.
