# S5: Writing a Copy Without Touching the Document

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. Pass, with
the batch export flag added to the write. Cloud documents were not tested:
the owner reports them deprecated for sync.

## Question

Does the SDK's document write save a full copy while leaving the document's
path, title, modified state, undo history, Recent Files and links alone? Can
it target a document that is not active? How long does it take? Can PDF
compatibility be turned off for the copy? What happens with cloud
documents, during type editing, during a modal dialog?

## Method

1. `drivers/S5-write.ps1`, in an Illustrator of its own, made fixtures
   (small, small without PDF compatibility, about 50 MB with an embedded
   noise image, and one with linked images). For each, it changed the
   document, wrote a copy through `spike-probes.s5.writeCopy`, and checked
   path, name, saved state, links, undo and redo, then opened the copy and
   compared layer and object counts. Three ways of writing:
   - `write`: `AIDocumentSuite::WriteDocument(file, "Adobe Illustrator Any
     Format Writer", false)`;
   - `saveCopy`: `WriteDocumentWithOptions` with `kFileFormatWrite |
     kFileFormatSaveCopyOption | kFileFormatSuppressUI`;
   - `batch`: the same plus `kFileFormatBatchExport`, which the SDK says
     keeps file format plug-ins from adding exported files to Recent Files.
2. It also wrote with two documents open, and, after quitting, read Recent
   Files from Illustrator's preferences file for copies that were written
   but never opened.
3. The sitting (`SITTING.md`, Part 4) wrote copies by hand: one with the
   title bar and File › Open Recent Files checked, one 10 s after arming
   while typing in a text frame, one while Document Setup was open.

## Data

| Fixture | `write` | `saveCopy` | `batch` |
| --- | --- | --- | --- |
| small | 645 ms | 402 ms | 368 ms |
| small, no PDF | 425 ms | 430 ms | 362 ms |
| linked | 409 ms | 429 ms | 383 ms |
| big (101 MB copy) | 1253 ms | 1140 ms | 954 ms |

- Every check passed for every fixture and way: path and name unchanged,
  still unsaved, links unchanged, undo still undoes the change, redo still
  redoes it, and the copy has the change.
- With two documents open, the active one is written; the call takes no
  document.
- PDF compatibility in the copy follows the document's own last save; no
  way of writing changes it.
- Recent Files: the `write` and `saveCopy` copies are listed; the `batch`
  copy is not. The sitting saw the same for a `write` copy: listed first.
- While typing: the copy came 10 s in, took 339 ms, and every typed
  character landed.
- With Document Setup open: the copy armed at 01:19:52 was written at
  01:20:10, as the dialog closed: idle tasks do not run in a modal dialog.
- The document's title and unsaved mark stayed through every copy.

## Answer

`WriteDocumentWithOptions(file, native format, kFileFormatWrite |
kFileFormatSaveCopyOption | kFileFormatSuppressUI | kFileFormatBatchExport,
nullptr, false, nullptr)` writes a full copy of the active document and
leaves everything else alone, Recent Files included; 101 MB in under 1 s.
Background documents cannot be targeted. PDF compatibility cannot be chosen
for the copy.

## Design Changed

- Snapshot Saver (`docs/snapshot-saver.md`): the write is the call above. The active
  document is written; a background document waits until it is active. The
  `pdfCompatible` setting is dropped. A write never runs inside a modal
  dialog, since idle tasks wait for it to close.

## Fallback

None needed: the batch export flag answers the Recent Files check that the
first two ways failed. Fallback B (active document only) is how the call
works anyway.
