# Snapshot Saver

Keeps timestamped backup copies of the documents you are working on, in a
folder of their own, every few minutes. The document itself is never
touched: it keeps its name, its place on disk, its unsaved changes and its
undo history. Also as a [quickstart](snapshot-saver_quickstart.md) and a
[cheatsheet](snapshot-saver_cheatsheet.md).

## What It Does

You open `Logo.ai` and work on it. Ten minutes after your first change, once
you pause for a few seconds, a copy appears in
`Documents\Illustrator PowerToys\Snapshots\Logo--1a2b3c4d\` named
`Logo--2026-11-28_14-05-33.ai`. Ten minutes later, if you changed it again,
another. The newest 20 are kept; older ones are deleted.

If Illustrator closes before you save, or you save over something you
wanted back, open a snapshot from that folder.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Snapshot Saver** in the list.
3. Switch it on.

Snapshot Saver starts off, because it writes files to your disk.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Every | 10 minutes | 1 to 240 minutes | Time from the last snapshot, or the first change, to the next |
| Keep per document | 20 | 1 to 500 | Older snapshots of a document are deleted beyond this |
| Snapshot folder | `{documents}/Illustrator PowerToys/Snapshots` | Any folder | Where snapshots go; `{documents}` is your Documents folder |
| Snapshot documents never saved | On | On, Off | Includes untitled documents |
| Wait for a pause of | 5 seconds | 0 to 60 seconds | A snapshot waits until you stop editing for this long |
| Skip documents larger than (Advanced) | 500 MB | 0 (no limit) to 100,000 MB | Judged from the last snapshot's size |
| Keep free on the disk (Advanced) | 1024 MB | 0 to 1,000,000 MB | No snapshot is written when less is free |

## How It Works

**When.** Each change you make (each step Undo would take back) marks the
document as changed. Once the interval has passed since its last snapshot,
or since its first change, and you have paused for the set time, the next
idle moment writes a copy. A document you have saved since your last change
is not copied: the file you saved is the backup.

**How.** The copy is written the way Save a Copy writes, with no dialog, and
it is kept out of File > Open Recent Files. It is written under a temporary
name first and renamed when complete, so a snapshot is never half a file.
A 100 MB document takes about a second.

**Which documents.** Only the document in front can be written. A document
in a background tab waits until you bring it to the front; its interval
keeps running meanwhile.

**Where.** Each document gets a folder named after it and eight letters and
digits worked out from its full path, so two files called `Logo.ai` in
different folders never mix. Untitled documents are filed under their name
and a key for this session of Illustrator, so `Untitled-1` today and
`Untitled-1` tomorrow stay apart.

**Pruning** deletes the oldest snapshots of a document, by file time, beyond
**Keep per document**. It only ever deletes files whose names match the
snapshot pattern; anything else you put in the folder is left alone.

**Snapshots and Data Recovery.** Illustrator's own Data Recovery keeps one
recovery copy per document for a crash and removes it when you save or
close. Snapshot Saver keeps several, dated, in a folder you choose, after
you save and close too. Leave Data Recovery on as well
(Preferences > File Handling).

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Window > PowerToys > Snapshots > Snapshot Now | None | Writes a snapshot of the front document at once |
| Window > PowerToys > Snapshots > Open Snapshot Folder | None | Shows the snapshot folder |
| Window > PowerToys > Snapshots > Open This Document's Snapshots | None | Shows the front document's snapshots |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**.

## Edge Cases and Limits

- While a dialog is open, nothing is written; the snapshot follows once the
  dialog closes.
- A document larger than the size limit is skipped once its first snapshot
  shows how large it is; the log says so.
- When the disk has less free than **Keep free on the disk**, snapshots
  pause and the module's page says so; they go on once there is room. When
  the folder cannot be made, such as on a drive that is gone, the page says
  so and the next interval tries again.
- A snapshot opened from the snapshot folder is not snapshot again.
- File names come from the clock at the time of writing; pruning goes by
  file times, so a clock change does not delete the wrong ones.
- Names are made safe for both Windows and macOS: characters such as `:` or
  `?` become `_`.
- Copies keep the document's own PDF compatibility from its last save.
- Untitled documents are written through Illustrator's export with default
  options, since they have no save options yet.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| No snapshots appear | The module is off, the interval has not passed, or the document was saved since the last change | Switch it on; wait; make a change |
| Snapshots stop for one document | It is over the size limit | Raise Skip documents larger than, or set 0 |
| "Snapshots are paused: the disk is nearly full" | Less free space than Keep free on the disk | Free some space or lower the setting |
| "Snapshots cannot be saved: the folder cannot be made" | The folder is on a missing drive or not writable | Choose another Snapshot folder; until then it tries again once an interval |
| A background document has no new snapshots | Only the front document can be written | Bring it to the front for a moment |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS; each snapshot's time and
size is logged.

## Windows and macOS Notes

- Long Windows paths are handled, so a deep snapshot folder works.
- On macOS the default folder is `~/Documents/Illustrator PowerToys/Snapshots`.
  macOS has not been tested yet; until it is, treat it as a preview.
