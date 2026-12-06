# Custom Layers Panel: Manual Checklist

Run with Illustrator 30.x in front, the Custom Layers Panel on with its
defaults, docked beside the native Layers panel, and a document
`Untitled-1.ai` with a few layers, a group, a clipping group, a compound
path and text. Record each result as pass, fail, or not run, with a note
for every fail. Rows marked "auto" are also checked by the
`custom-layers-panel*.mjs` scenarios through the panel's debug port. Each
phase adds its rows.

## Phase A: Read-Only Tree

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Close every document, open the panel | It says no document is open | | | auto |
| 2 | Open `Untitled-1.ai` | Its layers, top first, each with its color | | | auto |
| 3 | Open a layer with its arrow | Its objects under it, top first, each with an icon for its kind | | | auto |
| 4 | Rename a layer in the native panel, with a stopwatch or a screen recording | The name changes here within a fifth of a second | | | |
| 5 | Hide a layer in the native panel | The crossed eye shows here at once | | | auto |
| 5a | Lock a layer in the native panel | The lock shows here at once | | | |
| 6 | Draw a rectangle in an open layer | Its row appears at the top of that layer | | | auto |
| 7 | Drag a layer in the native panel to another place | It moves here too | | | |
| 8 | Make a layer non-printing (Layer Options) | Its name in italics | | | auto |
| 8a | Make a layer a template (Layer Options) | Its name dimmed and in italics | | | |
| 9 | Open a clipping group | The clipping path is underlined | | | |
| 10 | Look for a compound path and a symbol | No arrow on either | | | |
| 11 | Switch to another open document | Its layers show | | | |
| 12 | With 1,000 layers (`fixtures/make-large-doc.jsx`) | They load at once and scroll smoothly | | | auto |
| 13 | With a 10,000-object layer, open it and scroll to the end | 500 rows, then Show more brings the next 500; scrolling stays smooth | | | auto |
| 14 | Change Row height, Room after the last row, Indent and the end mark | Each applies at once | | | |
| 15 | Scroll speed 2 x, turn the wheel | It scrolls twice as far | | | |
| 16 | Turn on Show layers PowerToys adds, with Layers Bottom Cue on | The end marker is listed | | | |
| 17 | Switch the module off with the panel open | The panel says it is off and offers its settings | | | |
| 18 | Light and dark interface, docked and floating | It reads well in each | | | |

## Phase B: Toggles and Rename

Compare each result with the native Layers panel beside this one, and
check **Edit > Undo** after each: one Undo takes the change back whole.
"auto" rows are checked against Illustrator's scripting and its undo
count; the Edit menu's wording is row 33.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 19 | Click a layer's eye | It hides here and in the native panel | | | auto |
| 20 | Open that layer | Its objects' eyes are faint, their names lighter | | | auto |
| 21 | Edit > Undo | The layer shows again in both panels | | | auto |
| 22 | Click beside a layer's eye | The lock shows in both panels | | | auto |
| 23 | Alt-click (Option-click) a layer's eye | Every other layer hides | | | auto |
| 24 | Alt-click it again | They all show | | | auto |
| 25 | Alt-click a lock | Every other layer locks | | | auto |
| 26 | Hide and lock an object inside a layer | As the native panel shows it; one Undo each | | | auto |
| 27 | Double-click a layer's name with the mouse, type a new one, press Enter | Renamed in both panels | | | auto |
| 28 | Double-click a name, type, press Esc | The name is as it was; nothing to undo | | | auto |
| 29 | Clear a layer's name, press Enter | The name is as it was | | | auto |
| 30 | Clear an object's name, press Enter | It shows its default name, such as `<Path>` | | | auto |
| 31 | With Layers Bottom Cue's marker shown, look at its eye and lock | Off limits, with a tooltip saying why; Alt-click elsewhere leaves it alone | | | auto |
| 32 | Double-click a name, type, click another row's eye | The name is saved and that eye changes too | | | |
| 33 | Open the Edit menu after rows 19, 22, 23, 24, 25 and 27 | Undo PowerToys: Hide, Lock, Hide Others, Show All, Lock Others, Rename | | | |
| 34 | Click an eye with Illustrator in front, by eye or a screen recording | It changes at once, with no flicker back | | | |
| 35 | Hide a layer, then save, close and reopen the document | It is still hidden: the change is the document's | | | |
| 36 | Rename with a keyboard in another language, and with accents | The name is kept as typed | | | |

## Phase C: Selection Sync

Compare each result with the canvas and the native Layers panel. "auto"
rows make the canvas's selection by script; row 44 is the Selection tool's.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 37 | Click an object's row | It is selected on the canvas; its row is marked, its layer has the small mark and is current | | | auto |
| 38 | Ctrl-click (Cmd-click) another row, then the first again | Added, then taken away | | | auto |
| 39 | Click a group's row | The whole group is selected | | | auto |
| 40 | Click a row, then Shift-click one three rows down | Those four are selected | | | auto |
| 41 | Click a layer's row | Everything on it is selected, and it is the current layer | | | auto |
| 42 | Edit > Undo after rows 37 to 41 | It takes back your last real edit, not a selection | | | auto |
| 43 | Click a row in a locked layer | Nothing changes; a note says why | | | auto |
| 44 | Select an object on the canvas with the Selection tool | Its row is marked, and its layer | | | |
| 45 | Select with the Direct Selection tool, one point of a path in a group | The path is marked, the group and the layer have the small mark | | | |
| 46 | Scroll the panel away, then select an object on the canvas | The panel scrolls to its row | | | auto |
| 47 | Select All with 1,000 objects in a layer, open in the panel | All marked at once | | | auto |
| 48 | Shift-click from the first to the last of 1,000 rows | All selected at once | | | auto |
| 49 | Turn Follow and change the selection off | No marks; a click selects nothing | | | auto |
| 50 | Select on the canvas inside a closed layer | The layer's row has the small mark; it does not open | | | |
| 50a | Click the row of a layer with sublayers, then one object's row in it | Only the object and its layer are marked; the sublayers have no mark | | | auto |
| 50b | Click a row, press Ctrl+C (Cmd+C), then Ctrl+V (Cmd+V) | A copy is pasted, as with the canvas in front | | | auto |
| 50c | Click a row, then Ctrl+X, Ctrl+V, Ctrl+Shift+V and Ctrl+A in turn | Cut, Paste, Paste in Place and Select All, as with the canvas in front; in a rename box they work on the name | | | |

## Phase D: Drag to Reorder

Do each with the mouse, compare with the native Layers panel, and check
**Edit > Undo** after each: one Undo puts it all back, and no object is
lost. "auto" rows send the pointer events a mouse sends.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 51 | Drag an object to the upper edge of another row in its layer | A line shows; it moves above that row | | | auto |
| 52 | Drag an object to the lower edge of a row | It moves below it | | | auto |
| 53 | Drag an object to the middle of a group's row | A box shows; it goes into the group, at its top | | | auto |
| 54 | Drag an object to the middle of another layer's row | It goes into that layer, at its top | | | auto |
| 55 | Drag an object into a clipping group | It goes under the clipping path, and is clipped | | | auto |
| 56 | Select two objects, drag one of them into another layer | Both move, in their order | | | auto |
| 57 | Drag a layer above another layer | The layers change places | | | auto |
| 58 | Drag a layer to the middle of another layer | It becomes a sublayer | | | auto |
| 59 | Drag an object between two top-level layers | Red line; a note says objects go inside a layer | | | auto |
| 60 | Drag an object into a locked layer | Red box; a note says it is locked | | | auto |
| 61 | Drag a layer into a group | Refused, with a note | | | auto |
| 62 | Drag a clipping path out of its group | Refused, with a note | | | auto |
| 63 | Drag a group into a row inside itself | No line or box shows | | | |
| 64 | Start a drag, press Esc, let go | Nothing moves | | | auto |
| 65 | With 1,000 layers, hold a drag at the panel's bottom edge | The list scrolls, faster nearer the edge | | | auto |
| 66 | With Layers Bottom Cue's marker shown, drop a layer under it | The marker goes back last; one Undo takes back both | | | auto |
| 67 | Drag, and look at the rows on their way and the cursor | The dragged rows are faint; the cursor is a closed hand | | | |
| 68 | Click a row without moving the mouse | It selects; nothing moves | | | |

## Phase E: The Panel's Menu and Power Rename

The menu is the panel's own, behind the button at its top right. Check
**Edit > Undo** after each rename: one Undo puts every name back.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 69 | Open the panel's menu | Power Rename…, the three switches, unchecked, and Panel Settings… | | | auto |
| 70 | Choose Group Keeps Top Layer Name, then open the menu again | It is checked, and on in the panel's settings; choosing it again turns both off | | | auto |
| 71 | Choose Panel Settings… | PowerToys Settings opens at this panel's page | | | |
| 72 | Close every document, open the menu | Power Rename… is dimmed | | | auto |
| 73 | Select three paths, choose Power Rename…, leave Find empty, Replace `Leaf ${}`, press Enter | The preview lists Leaf 1 to Leaf 3 as you type; Enter names them, here and in the native panel | | | auto |
| 74 | Edit > Undo after row 73 | Every name back at once; the Edit menu said Undo PowerToys: Power Rename | | | auto |
| 75 | Find `(\d+)` with Regular expression on, Replace `#$1` | Each number in a name gets a # before it | | | |
| 76 | Find `(` with Regular expression on | An error under the fields; Rename is off | | | auto |
| 77 | All rows shown, Layers only, Case UPPERCASE | Every layer shown in capitals; objects as they were | | | auto |
| 78 | Find matching all of a layer's name, Replace empty | The preview says a layer needs a name; Rename leaves that layer as it was | | | auto |
| 79 | Tab through the sheet, then Esc | The focus moves field to field; Esc closes it, nothing renamed | | | |
| 79a | Click the canvas, choose Power Rename… from the menu, type `Mid`, press Tab, type `Middle` | The text goes into Find and Replace with; Illustrator's tool, panels and colors stay as they were | | | |
| 80 | Turn on Drag-n-Copy Layer Moves Down; Alt-drag (Option-drag) a named object on the canvas | The copy, with the same name, is right below its original, here and in the native panel | | | |
| 81 | Edit > Undo after row 80 | One Undo takes the copy away | | | |
| 82 | Alt-drag two objects of one layer with another between them | Each copy is right below its own original | | | |
| 83 | Turn on Group Keeps Top Layer Name; select Leaf (the top one) and Stem, then Object > Group | The group is named Leaf; one Undo takes back the group and its name | | | auto |
| 84 | As row 83, with the top object unnamed | The group takes the first name below it, or stays `<Group>` when none has one | | | auto |
| 85 | Turn on Pathfinder Keeps Top Layer Name; select Leaf (the top one) and Stem, then Pathfinder Unite | The result is named Leaf; one Undo puts both back | | | |
| 86 | As row 85, with Minus Front, Exclude and Divide | Named after the top object each time | | | |
| 87 | Each switch off, as rows 80, 83 and 85 | As Illustrator does: the copy above, `<Group>`, `<Path>` or `<Compound Path>` | | | |
