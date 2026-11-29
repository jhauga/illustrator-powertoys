# PowerToys Settings: Manual Checklist

Run with a test build (it has the Template module), Illustrator 30.x, and a
new document named `Untitled-1.ai`. Record each result as pass, fail, or not
run, with a note for every fail. Rows marked "auto" are also checked by the
integration scenarios named in the last column; run them by hand only when
those scenarios cannot run.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Open Edit > Preferences (Illustrator > Settings on macOS) | **PowerToys Settings…** is in the menu | | | `template-persist` |
| 2 | Choose it within a few seconds of Illustrator starting | The window opens once Illustrator has finished starting, without a second click | | | |
| 3 | Choose Window > PowerToys > Settings… | The same window comes to the front | | | `window-open` |
| 4 | First run, or with Show the welcome page on | The window opens on **Welcome**, listing every module with its switch | | | `settings-form` |
| 5 | Choose **Done** on Welcome | General shows; the next opening starts on General | | | |
| 6 | Select Template; use Tab through the page | Every control is reached in order with a visible focus ring | | | |
| 7 | Type in Greeting | Nothing is saved while typing; about a third of a second after stopping, it is | | | `settings-form` |
| 8 | Type `9` in Speed | "Speed must be at most 5 x" shows under it; the saved value stays | | | `settings-form` |
| 9 | Choose Fancy under Mode | Tone appears and the change applies at once | | | `settings-form` |
| 10 | Add a name, then one with a digit, then remove it | The first is saved, the second refused with a reason, the removal saved | | | `settings-form` |
| 11 | Choose… beside Folder and pick a folder | The system's folder chooser opens; the path shows and is saved | | | |
| 12 | Type `c:/Temp/ipt//` in Folder | It is stored as `C:\Temp\ipt`; `Backups` alone is refused | | | `settings-form` |
| 13 | Click Hold keys and press Shift, then Alt, then let go | It shows `Shift + Alt` (on macOS, `Shift + Option`) and is saved | | | `settings-form` |
| 14 | Click Shortcut, press Ctrl alone and let go | "Add a key besides the modifiers"; nothing is saved | | | |
| 15 | Click Shortcut, press Ctrl+K, then Esc on a second try | `Ctrl + K` is saved; Esc leaves it as it was | | | `settings-form` |
| 16 | Press the Windows key in a key box | "The Windows key belongs to the system"; nothing is saved | | n/a | |
| 17 | Open Advanced and type `#abc` in Color | It is stored as `#AABBCC`; the swatch matches | | | `settings-form` |
| 18 | Switch on Show experimental settings in General | Template gains Preview feature, tagged Experimental | | | |
| 19 | Choose **Reset to defaults** on Template | Every Template value goes back; messages clear | | | `settings-form` |
| 20 | Switch Template on, then off | The dot and the words follow; Window > PowerToys > Template: Say Hello greys while off | | | `template-module` |
| 21 | Quit and restart Illustrator | Template is still off, with its changed values | | | `template-restart` |
| 22 | Choose Open docs on a module page | The module's page opens in the browser | | | |
| 23 | Open About | Version matches `VERSION`; host, system and folders are right; the folder buttons open them | | | `settings-form` |
| 24 | Set Theme to Light, then Dark, then Follow Illustrator | The window changes at once; Follow matches Illustrator's brightness | | | `settings-form` |
| 25 | With Follow Illustrator, change Illustrator's brightness (Preferences > User Interface) | The window follows without reopening | | | |
| 26 | Leave a `startup.sentinel` in the settings folder and start Illustrator | A safe-mode banner gives the reason; **Enable modules again** turns modules on | | | `safe-mode`, `safe-mode-banner` |
| 27 | Edit `settings.json` by hand while Illustrator runs, then switch back to it | The window shows the new values after Illustrator comes to the front | | | |
| 28 | Replace `settings.json` with `not json` and start Illustrator | It is set aside as `settings.json.bad-<date>-<time>` and defaults load | | | |
| 29 | Close the window, quit Illustrator | Nothing is reported; the next start is not in safe mode | | | |
| 30 | Save a document holding a layer tagged by a module that is off, then reopen it | The empty tagged layer is gone; the document is not marked as changed | | | `decorative-layers` |
