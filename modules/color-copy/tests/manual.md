# Color Copy: Manual Checklist

Run with Illustrator 30.x, Color Copy on, and two new documents: an RGB one
and a CMYK one, each named like `Untitled-1.ai`. Compare each result with
the Color panel (set to the same color mode) and record pass, fail, or not
run, with a note for every fail. Rows marked "auto" are also checked by
`color-copy.jsx` and `color-copy-shortcut.jsx`.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Open the Edit menu | **Copy Color** sits after the paste commands, with Copy Fill, Copy Stroke, Copy Fill As and Copy Stroke As | | | auto |
| 2 | RGB document: fill a rectangle with R 26 G 43 B 60, choose Copy Fill, paste in a text editor | `#1A2B3C` | | | auto |
| 3 | Copy Fill As > RGB, CMYK, HSL, CSS | `rgb(26, 43, 60)`; the Color panel's CMYK, rounded; `hsl(210, 40%, 17%)`; `--color-1: #1A2B3C;` | | | auto |
| 4 | Give the rectangle an orange stroke and choose Copy Stroke | The stroke's HEX, matching the Color panel | | | auto |
| 5 | CMYK document: fill with C 10 M 20 Y 30 K 0; Copy Fill As > CMYK, then Copy Fill | `cmyk(10%, 20%, 30%, 0%)`; the HEX the Color panel shows | | | auto |
| 6 | Make a global swatch `Brand Blue`; fill with it at 100%, then at 50% tint; Copy Fill As > CMYK and > CSS | Full values, then half; `--brand-blue: …;` | | | auto |
| 7 | Turn on Add swatch names and choose Copy Fill on the global color | `#… Brand Blue` | | | auto |
| 8 | Fill with a Pantone (Lab) spot color from a color book; Copy Fill As > RGB | Matches the Color panel's RGB within 1 | | | auto |
| 9 | Select three objects with different fills; Copy Fill | One color per line, top object first | | | auto |
| 10 | Set Several colors to A JSON list and copy again | `["#…", "#…", "#…"]` | | | auto |
| 11 | Select an object with a two-stop gradient; Copy Fill | The two stop colors, one per line | | | auto |
| 12 | Fill with a pattern; Copy Fill, then turn on List patterns by name and copy again | An alert and nothing copied; then `pattern: <name>` | | | |
| 13 | Deselect everything and choose Copy Fill | An alert sounds; the clipboard keeps its text | | | auto |
| 14 | Select text with the Type tool and choose Copy Fill | The selected text's color | | | |
| 15 | Assign a key in Edit > Keyboard Shortcuts to Copy Stroke and press it | The stroke is copied | | | |
| 16 | Set Copy Fill shortcut to Ctrl + Alt + 9, restart Illustrator, press it | The fill is copied; the key shows beside Copy Fill | | | auto |
| 17 | Switch Color Copy off | Its menu items grey out | | | |
