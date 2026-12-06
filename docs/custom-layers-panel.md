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
here, rename many at once with Power Rename, and copy and paste from the
panel. What you do in the native panel or on the canvas shows here too.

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
select everything on that layer and make it the current layer. With the
panel in front, Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A (Cmd on macOS) copy, cut,
paste and select all, as on the canvas. Select
something on the canvas and its row is marked here, with a smaller mark on
the layer or group that holds it.

Drag a row to move it: a line shows where it will go, above or below
another row, or a box when it will go into a layer or group. Drag a
selected row and every selected row moves with it, in the same order.

The button at the panel's top right opens its menu. **Power Rename…**
renames many rows at once, with a preview. Three switches change what
Illustrator does with copies and new objects: **Drag-n-Copy Layer Moves
Down** puts an Alt-drag copy below its original, and **Pathfinder Keeps
Top Layer Name** and **Group Keeps Top Layer Name** give a Pathfinder
result or a new group the name of the top object it was made from.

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
| Drag-n-Copy Layer Moves Down | Off | On, Off | An Alt-drag (Option-drag) copy goes below its original, not above it |
| Pathfinder Keeps Top Layer Name | Off | On, Off | A Pathfinder result takes the name of the top object it was made from |
| Group Keeps Top Layer Name | Off | On, Off | A new group takes the name of its top object |
| Rows sent at a time (Advanced) | 500 | 50 to 2000 | How many children of an opened row come at once |

Row height, room after the last row, the end mark, the indent and the
scroll speed apply as you change them. The three switches are also in the
panel's menu, checked when on; turning one on in either place turns it on
in both.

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

## Power Rename

Choose **Power Rename…** from the panel's menu. A sheet covers the panel,
and its preview lists each name that changes, and what it becomes, as you
type. Press Enter or **Rename** to rename them all, as one step in **Edit
> Undo** (**Undo PowerToys: Power Rename**); press Esc or **Cancel** to
close it and rename nothing.

| Field | What it does |
| --- | --- |
| Find | The text to look for in each name. Left empty, it is the whole name |
| Replace with | What goes in its place; `${}` numbers the rows |
| Regular expression | Find is a regular expression, and `$1` in Replace with is its first group |
| Match all | Every match in a name, not only the first |
| Case sensitive | Find tells capitals from small letters |
| Case | As typed, lowercase, UPPERCASE, Title Case, or Capitalize Each Word |
| Rename | The selected rows, or all the rows shown; layers, objects, or both |

`${}` counts 1, 2, 3 down the rows Find is in, top first.
`${start=10,increment=5,padding=3}` counts 010, 015, 020: each part can be
left out, in any order.

| To | Find | Replace with |
| --- | --- | --- |
| Number the selected rows Part 01, Part 02 and on | (empty) | `Part ${padding=2}` |
| Change Draft to Final in every name | `Draft` | `Final` |
| Put a # before each number | `(\d+)`, with Regular expression | `#$1` |

- The rows are those the panel shows: rows inside a closed layer, past a
  **Show more** row, or in a layer PowerToys adds are left as they are.
- A layer always keeps a name: one Find and Replace would leave empty is
  marked in the preview and keeps its name. An object left with an empty
  name gets its default name again.
- An object showing its default name, such as `<Path>`, is renamed by Find
  and Replace with, not by Case alone.
- The sheet keeps what you typed and chose until the panel closes.

## The Menu's Switches

**Drag-n-Copy Layer Moves Down.** Illustrator puts an Alt-drag
(Option-drag on macOS) copy right above its original. With this on, each
copy goes right below its own original instead, with the same name. Drag
two objects and each copy goes below its own.

**Pathfinder Keeps Top Layer Name.** A Pathfinder result is named
`<Path>`, `<Compound Path>` or `<Group>`. With this on, it takes the name
of the top object it was made from: Unite on Leaf, above, and Stem makes
Leaf.

**Group Keeps Top Layer Name.** A new group is named `<Group>`. With this
on, **Object > Group** names it after its top object.

When the top object has no name of its own, the first one below it with a
name is used; when none has one, Illustrator's name stays. Each switch
does its part in the same undo step as the drag, the Pathfinder button or
the group, so one **Edit > Undo** takes back both. The switches work while
the module is on, with the panel open or not.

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
| Panel menu > Power Rename… | None | Renames many rows at once |
| Panel menu > Drag-n-Copy Layer Moves Down | None | On or off: an Alt-drag copy goes below its original |
| Panel menu > Pathfinder Keeps Top Layer Name | None | On or off: a Pathfinder result keeps the top name |
| Panel menu > Group Keeps Top Layer Name | None | On or off: a new group keeps the top name |
| Panel menu > Panel Settings… | None | Opens this panel's page in PowerToys Settings |

The panel menu is behind the button at the panel's top right. Any item of
Illustrator's own menus can take a shortcut in **Edit > Keyboard
Shortcuts**; the panel menu's items cannot.

| Key | Where | What it does |
| --- | --- | --- |
| Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+A (Cmd on macOS) | The panel in front | Illustrator's Copy, Cut, Paste and Select All |
| Enter, Esc | Power Rename | Rename, or close and rename nothing |
| Tab | Power Rename | The next field |

Other shortcuts, such as Ctrl+Shift+V for Paste in Place, go on to
Illustrator. In a name being typed, the keys edit the text.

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
- The Pathfinder panel tells PowerToys nothing, so **Pathfinder Keeps Top
  Layer Name** knows a result by what it leaves: the objects selected are
  gone, and one new path, compound path or group with no name is selected,
  in a new undo step. A command that does the same, such as **Object >
  Path > Join**, gets the name too. **Effect > Pathfinder** changes no
  names.
- **Drag-n-Copy Layer Moves Down** moves copies made by an Alt-drag on the
  canvas. A copy made with **Edit > Copy** and **Paste in Front** stays
  where Illustrator puts it.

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
| Power Rename's Rename button is off | Find is not a regular expression, or no name would change | The line under the fields says which |
| A new group or a Pathfinder result keeps `<Group>` or `<Path>` | Its switch is off, or none of the objects had a name of its own | Turn the switch on in the panel's menu, or name the top object first |
| Power Rename's sheet opens, but typing changes tools (macOS) | The panel did not get the keyboard | Click in Find, then type |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

The panel is the same on both. On macOS it is written but has not been tried
on a Mac yet. On Windows, Power Rename takes the keyboard from Illustrator
when it opens from the panel's menu; on macOS it does not yet, so click in
Find before typing.
