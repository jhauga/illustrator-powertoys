# Command Palette: Manual Checklist

Run with Illustrator 30.x, the Command Palette on with its defaults, and a
document `Untitled-1.ai` with a few shapes. Record each result as pass,
fail, or not run, with a note for every fail. Rows marked "auto" are also
checked by `command-palette.mjs` through the window's debug port.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Press Ctrl+Alt+Shift+Q (Command+Option+Shift+Q) for the first time | The palette opens near the top of Illustrator's window within about a second, the box focused | | | |
| 2 | Press Esc | It closes, and the keyboard is Illustrator's again | | | auto |
| 3 | Press the shortcut again | It is back at once, the box empty | | | auto |
| 4 | Type `select all` and press Enter | Every shape is selected; the palette is gone | | | auto |
| 5 | Press the shortcut | Select All is first, as a recent command | | | auto |
| 6 | Type `nl` | New Layer is among the first results | | | |
| 7 | Type `outline str`, select a shape first, press Enter | The stroke is outlined | | | |
| 8 | Run a command that opens a dialog, such as Document Setup | The dialog opens as from its menu | | | |
| 9 | Run Show Rulers, then open the palette again | The rulers show; note the name the list gives it now | | | |
| 10 | Click outside the palette while it is open | It closes | | | |
| 11 | Type `powertoys` | PowerToys' own menu items are listed, under Window > PowerToys | | | auto |
| 12 | With no document open, run Print | Illustrator does nothing or says why; note which | | | |
| 13 | Edit > Keyboard Shortcuts, Menu Commands, Window > PowerToys | Command Palette shows Ctrl+Alt+Shift+Q | | | auto |
| 14 | Set Results shown to 5 and type `s` | Five results | | | |
| 15 | Switch the module off and press the shortcut | Nothing opens; the menu item is greyed | | | |
