# S6: Document Edits From Notifiers

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. The rules
are below; the stress run is clean with the marker moved rather than
re-created. One fallback is taken: the marker can reach saved files. The
other, undo modes lost from idle time, was closed in P6 (below).

## Question

Which edits are safe inside notifier callbacks and which must be deferred?
How does a module keep its edits out of the undo history, or merge them
into the person's step? Do the write notifiers fire for Save, Save As, Save
a Copy, Export As, Export for Screens, Data Recovery, cloud saves and our
own snapshot writes, and does an edit made in them land in the file and
change the modified state? Is there an undo and redo signal?

## Method

1. `drivers/S6-edits.ps1`, in an Illustrator of its own:
   - save kinds: the probe adds a marker layer in the write preprocess
     notifier and removes it in postprocess (`insertInPre`), or strips an
     existing marker in pre and puts it back in post (`stripInPre`), for a
     script's `save()`, `saveAs()`, PNG export, Export for Screens, the
     probe's copy write, and the native Save command run by
     `InvokeMenuAction` (`menuSave`); then it reopens the file and looks for
     the marker;
   - undo kinds: a scripted step, then a probe edit in each `AIUndoSuite`
     kind (standard, silent, append), run at once and deferred to idle
     time, then two undos and two redos;
   - the notifier sequence around `app.undo()` and around the native Undo
     and Redo commands;
   - stress: 200 layer reorders, undos and redos while the probe keeps a
     marker layer last, in each undo kind, with the swatch logger on; once by
     deleting and re-inserting the marker, once by `AIArtSuite::ReorderArt`
     of the marker's layer group below the last layer's (`-KeepHow move`).
2. The sitting (`SITTING.md`, Part 4) saved with Ctrl+S (Save in Background
   is on in the owner's preferences), used Save a Copy, and waited through a
   Data Recovery save, with `insertInPre` on.

## Data

### Write notifiers

| Save | Notifiers | `insertInPre`: marker in the file | `stripInPre`: file clean | Saved afterwards |
| --- | --- | --- | --- | --- |
| Script `save()`, `saveAs()` | pre and post | yes | yes | yes |
| Native Save run from a script call | pre and post | yes | yes | yes |
| Probe copy write (S5) | pre and post | yes | yes | stays unsaved, as a copy should |
| Save a Copy, by hand | pre and post | yes | (not tried) | stays unsaved |
| Ctrl+S, by hand, Save in Background on | pre and post | **no** | (not tried) | yes |
| PNG export, Export for Screens | fire | (no Illustrator file) | | stays unsaved |
| Data Recovery (every 30 s, into its `.aid` database) | **none** | | | |

The Ctrl+S file lacked a marker added in pre, so a background save writes
what the document held before the notifier ran. Stripping in pre would leave
the marker in that file.

### Undo kinds

| Kind | Run inside a script call | Deferred to idle time |
| --- | --- | --- |
| standard | its own step: the first undo removes only the probe's layer | the layer survives undo; its name does not |
| append | joins the step before: one undo removes both | the same |
| silent | joins the step before, and redo loses it | the same |

From idle time `AIUndoSuite::SetKind` changes nothing: the edit splits
across the person's last step.

### Undo signals

- `app.undo()` and `app.redo()` from a script fire no command notifier;
  the core's `duringUndo` stays false.
- The native Undo and Redo commands (what Ctrl+Z and the Edit menu run) fire
  "AI Command Notifier: Before Undo" and "After Undo" (and the Redo pair);
  every notifier after them, layers, selection and swatch list included,
  arrives with `duringUndo` true.

### Stress, 200 operations each

| Keeping the marker last by | none (control) | standard | silent | append |
| --- | --- | --- | --- | --- |
| deleting and re-inserting | clean | crash after 38 | crash after 22 | crash (COM fault) |
| moving the layer group | clean | clean, marker last | clean, marker last | clean, marker last |

The same crash offset came twice with delete and re-insert. With the move,
`ReorderArt` never failed (`moveErrors: 0`, 40 to 42 moves per run).

## Answer: the Rules

1. **Defer edits** that respond to document changes to an idle task,
   debounced, never inside the notifier that reported the change. Edits in
   the write notifiers themselves run in the callback.
2. **Move layers, never delete and re-insert them** in response to layer
   changes: `ReorderArt` on the layer's group (`GetFirstArtOfLayer`) with
   `kPlaceBelow` the last layer's group.
3. **Undo modes need an undo context.** Inside a call that has one (a menu
   command, a notifier, a script message) `standard`, `append` and `silent`
   behave as above. A deferred edit from a timer has none, so `EditHost`
   runs deferred edits through a hidden menu item of the core, invoked with
   `InvokeMenuAction`, so Illustrator opens a transaction for them (P6
   checks this). Until that holds, deferred edits are limited to repairs
   that are safe to repeat (moving the marker, restoring a color), and
   `silent` is never used, since redo loses it.
4. **Skip changes during undo and redo.** The core's `duringUndo` is
   right for the native commands; script undo gives no signal, so every
   deferred edit must be idempotent.
5. **Do not count on the write notifiers to keep content out of files.**
   Background saves ignore edits made in them and Data Recovery fires none.
   Decorative content stays tagged so it can be found in any file.
6. **The modified state** is left alone by edits in the write notifiers:
   the document is saved after a save, and unsaved after a copy.

These rules become `core/host/EditHost.cpp` behavior in P6.

## P6 Check of Rule 3

The hidden menu item did not give deferred edits an undo context: run with
`InvokeMenuAction` from an idle tick, its handler stays in the timer's
context, and an edit made there splits across the person's last step as
before (the layer survived Undo; its name did not).

What works instead: the core posts the deferred edit to the operating
system's event loop (a message-only window on Windows, the main dispatch
queue on macOS) and runs it there inside an app context it pushes itself.
The SDK groups everything in one such context into one undoable operation,
and `tools/integration/scenarios/edit-context.jsx` shows, on 30.8.2:

| Kind | One Undo after the deferred edit |
| --- | --- |
| standard (`Normal`) | takes back the edit alone; Redo brings it back |
| append (`MergeWithUser`) | takes back the edit and the step before it |
| silent (`Silent`) | never takes back the edit on its own |

A deferred edit waits while a modal dialog has Illustrator's main window,
and runs from idle time, without an undo step of its own, only when
nothing can be posted. Rule 3's limit to repairs that are safe to repeat
now applies to that fallback alone; rule 4 still asks every deferred edit
to be idempotent.

Four more rules came from later integration runs (P10). A notifier handler
never reads the document, it schedules an idle task that does. A script
that closes the last document and adds one in the same call can fault
inside Illustrator's scripting (an access violation in `Illustrator.exe`
called from `ScriptingSupport.aip`, seen as `RPC_E_SERVERFAULT` or a hang;
Illustrator's own `AIHangMonitor.log` and `AIGeneral_1.log` show it). It
does so without the plug-in too, in two runs of three at one round every
0.3 s, but at one every 0.4 s it did not without the plug-in (none of
three runs of 60 rounds) and did in five of six with it, while the core
read every layer's tags in the document notifiers, which also come while
Illustrator is still making a new document. Read at idle time, none of
four runs failed. Scenarios keep a document open across such a change.
Nothing inside an edit may turn the event loop: `EditHost` forced a redraw
(`RedrawDocument`) at the end of each edit, and with a CEP window open that
redraw let the next script call run inside the edit, closing and opening
documents under it until Illustrator stopped answering or crashed. A call
trace showed it; the redraw is gone, since Illustrator redraws once the
plug-in returns. The reverse is guarded as well: the event loop also turns
inside Illustrator's own work, when a script call or a save pumps
messages, so the posted callback first asks whether an app context is
already open (`AIAppContextSuite::DoesAppContextExist`) and, if one is,
makes no SDK call at all: the edit waits for the next idle tick, which
posts it again. And Illustrator marks a document changed about a tenth of a
second after an edit has finished, so a Silent edit that found the document
clean keeps it clean for a second afterwards, unless the person makes an
undoable change or another document comes forward.

## Design Changed

- Layers Bottom Cue (`docs/layers-bottom-cue.md`): the marker moves by
  `ReorderArt` of its layer group. `stripMarkerOnSave` becomes best effort: it
  keeps the marker out of Save As, Save a Copy, script saves and snapshot
  copies, not out of a background Save; a saved marker is removed when its file
  is opened while the module is off. The same holds for `restoreColorOnSave`.
- `EditHost` (`core/host/EditHost.h`): deferred edits run through a core
  menu item for an undo context; `silent` is reserved for edits inside an
  existing context.
- Snapshot Saver: copies fire the write notifiers, so the marker is
  stripped from snapshots.

## Fallback

- From the S6 fallback for the write notifiers: the marker may be saved; it
  stays tagged and is removed on open when the module is off, and the
  setting's docs say so.
- From the S6 fallback for silent edits, until P6 shows the menu-item route
  works: marker and highlight edits carry the undo label "PowerToys: Bottom
  Cue", and the module ignores changes during undo and redo.
