# Layers Bottom Cue: Manual Checklist

Run with Illustrator 30.x, Layers Bottom Cue on in end marker mode, and a
document `Untitled-1.ai` with four layers. Record each result as pass, fail,
or not run, with a note for every fail. Rows marked "auto" are also checked
by `layers-bottom-cue.jsx`.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Open the Layers panel | `▁▁▁▁▁ end ▁▁▁▁▁` is last: hidden, locked, not printing; the document is not marked changed | | | auto |
| 2 | Drag a layer under the marker | The marker is last again a moment later | | | auto |
| 3 | Press Ctrl+Z (Cmd+Z) once | Your drag and the repair go back together; the marker stays last | | | |
| 4 | Show and unlock the marker in the panel | It is hidden and locked again | | | |
| 5 | Rename the marker | Its name goes back to the setting's | | | |
| 6 | Delete every layer but the marker | A `Layer 1` appears above it and is current | | | auto |
| 7 | Copy art from a document with Paste Remembers Layers on, paste into the marker's position | If art lands in the marker it becomes an ordinary visible layer and a new marker appears below | | | |
| 8 | Save As a new file, then reopen it with the module off | No marker in the file; the document showed as saved right after saving | | | auto |
| 9 | With Save in Background on, press Ctrl+S, then reopen the file with the module off | Any marker the file kept is gone, and the document is not marked changed | | | |
| 10 | Snapshot Saver on: Snapshot Now, then open the snapshot | No marker in the snapshot | | | |
| 11 | Enter isolation mode on a group | Nothing in the Layers panel changes until you leave it | | | |
| 12 | Switch to A color on the bottom layer | The marker goes; the bottom layer is `#FF00FF` | | | auto |
| 13 | Drag another layer to the bottom | The highlight moves; the old bottom layer has its own color again | | | auto |
| 14 | Change the highlighted layer's color in Layer Options | It becomes that layer's own color, and the highlight comes back | | | |
| 15 | With two documents open, switch the module off, then bring the other forward | The front one is cleaned at once, the other when it comes forward | | | auto |
| 16 | Run a script that reads the last layer | It reads the marker (documented) | | | |
