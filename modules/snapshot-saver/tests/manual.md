# Snapshot Saver: Manual Checklist

Run with Illustrator 30.x, Snapshot Saver on, Every set to 1 minute and
Wait for a pause of set to 5 seconds, and a saved document such as
`Logo.ai`. Record each result as pass, fail, or not run, with a note for
every fail. Rows marked "auto" are also checked by `snapshot-saver.jsx`.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Make a change and keep working for over a minute | No snapshot while you keep editing; one within seconds of a 5-second pause | | | auto |
| 2 | Look at the title bar and File > Open Recent Files | The title still shows `Logo.ai` and its unsaved mark; the snapshot is not in Recent Files | | | auto |
| 3 | Choose Edit > Undo, then Edit > Redo | Both work as before the snapshot | | | |
| 4 | Open This Document's Snapshots | The folder `Logo--<8 characters>` with `Logo--<date>_<time>.ai` in it | | | auto |
| 5 | Open the snapshot | It holds the change; close it | | | auto |
| 6 | Save `Logo.ai`, wait two minutes without changes | No new snapshot | | | |
| 7 | Set Keep per document to 2 and choose Snapshot Now three times | Two snapshots remain, the newest among them | | | auto |
| 8 | Put a file `notes.txt` in the document's snapshot folder and prune again | `notes.txt` is still there | | | |
| 9 | Make a new document, draw, choose Snapshot Now, then close it | A folder `Untitled-1--<8 characters>`; no dialog; the document stays untitled and unsaved, and closing asks to save; not in Recent Files | | | auto |
| 10 | Turn off Snapshot documents never saved and wait an interval | No new untitled snapshot | | | |
| 11 | Open a second document, change both, keep one in back for an interval | Only the front one is copied; the other is copied after you bring it forward | | | |
| 12 | Open Document Setup when a snapshot is due | Nothing is written until the dialog closes | | | |
| 13 | Set Snapshot folder to a drive letter that does not exist | The module's page says the folder cannot be made; Illustrator is not interrupted; the log has one line an interval, not one a second | | | |
| 14 | Open a snapshot from the snapshot folder and change it | No snapshot of the snapshot | | | |
| 15 | Switch Snapshot Saver off | No more snapshots; existing ones stay | | | |
