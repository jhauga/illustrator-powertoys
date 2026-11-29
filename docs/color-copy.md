# Color Copy

Copies the fill or stroke color of the selection to the clipboard as text,
in the format you need: HEX, RGB, CMYK, HSL or a CSS custom property. Also
as a [quickstart](color-copy_quickstart.md) and a
[cheatsheet](color-copy_cheatsheet.md).

![Edit > Copy Color, with Copy Fill As open: HEX, RGB, CMYK, HSL and CSS](assets/screens/color-copy-menu.png)

## What It Does

Select an object in `Untitled-1.ai` whose fill is the swatch `Brand Blue`,
then choose **Edit > Copy Color > Copy Fill**. The clipboard now holds
`#1A2B3C`, ready to paste into a style sheet, a chat or a ticket. The
**Copy Fill As** and **Copy Stroke As** submenus give the other formats:

| Format | One color | With the swatch's name |
| --- | --- | --- |
| HEX | `#1A2B3C` | `#1A2B3C Brand Blue` |
| RGB | `rgb(26, 43, 60)` | `rgb(26, 43, 60) Brand Blue` |
| CMYK | `cmyk(10%, 20%, 30%, 0%)` | `cmyk(10%, 20%, 30%, 0%) Brand Blue` |
| HSL | `hsl(210, 40%, 17%)` | `hsl(210, 40%, 17%) Brand Blue` |
| CSS | `--color-1: #1A2B3C;` | `--brand-blue: #1A2B3C;` |

With several objects selected, or a gradient, every color is copied, one per
line, each only once.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Color Copy** in the list.
3. Switch it on.

Color Copy starts on: it changes nothing in documents and acts only when
you choose one of its menu items.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Format for Copy Fill and Copy Stroke | HEX | HEX, RGB, CMYK, HSL, CSS custom property | The format of the two plain items |
| HEX in capitals | On | On, Off | `#1A2B3C` or `#1a2b3c` |
| Start HEX with # | On | On, Off | `#1A2B3C` or `1A2B3C` |
| RGB style | `rgb(26, 43, 60)` | `rgb(26, 43, 60)`, `26, 43, 60` | With or without `rgb( )` |
| CMYK style | `cmyk(10%, 20%, 30%, 0%)` | `cmyk(10%, 20%, 30%, 0%)`, `C10 M20 Y30 K0` | With or without `cmyk( )` |
| Value in CSS | HEX | HEX, rgb(), hsl() | What follows the name in CSS output |
| Add swatch names | Off | On, Off | Adds the name of a global or spot color after its value |
| Several colors | One per line | One per line, Separated by commas, A JSON list | How a list is joined |
| Leave out repeats | On | On, Off | Lists each color once |
| List patterns by name (Advanced) | Off | On, Off | Adds `pattern: <name>` for pattern paints |
| Copy Fill shortcut (Advanced) | None | Ctrl (Command on macOS), a letter or digit, optional Shift and Alt | A default key for Copy Fill, from the next start |
| Copy Stroke shortcut (Advanced) | None | The same | A default key for Copy Stroke, from the next start |

## How It Works

**Which colors.** Color Copy reads the paint the Color panel shows for the
selection. When every selected object shares it, that one color is copied;
when they differ, each object's own fill or stroke is copied, from the top
of the stacking order down.

**Exact values.** Each color is converted with Illustrator's own color
conversion and the document's color profiles, so a CMYK document gives the
same HEX that Illustrator would. RGB values are whole numbers from 0 to 255;
CMYK and HSL percentages are whole numbers, rounded half up. HSL is worked
out from the RGB values.

**Global and spot colors** give the values of their tint: a 50% tint of
`cmyk(100%, 50%, 0%, 0%)` copies as `cmyk(50%, 25%, 0%, 0%)`. Spot colors
defined in Lab, as color book swatches often are, are converted from Lab.

**CSS** names a color after its swatch: `Brand Blue` becomes
`--brand-blue`, `Accent Color 2` becomes `--accent-color-2`. Colors without a
swatch name are numbered, `--color-1`, `--color-2`, in the order copied.

**Gradients** give the color of each stop, in order. **Patterns** have no
single color; they are skipped unless **List patterns by name** is on.

Color Copy never changes the document.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Edit > Copy Color > Copy Fill | None | Copies the fill in the chosen format |
| Edit > Copy Color > Copy Stroke | None | Copies the stroke in the chosen format |
| Edit > Copy Color > Copy Fill As > HEX, RGB, CMYK, HSL, CSS | None | Copies the fill in that format |
| Edit > Copy Color > Copy Stroke As > HEX, RGB, CMYK, HSL, CSS | None | Copies the stroke in that format |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**, under
Menu Commands. The two shortcut settings give Copy Fill and Copy Stroke a
default key, applied when Illustrator starts.

## Edge Cases and Limits

- With nothing selected, or a fill or stroke of None, nothing is copied:
  the clipboard keeps what it had, and the system alert sounds.
- While editing text with the Type tool, the color of the selected text is
  copied, as the Color panel shows it.
- An object with several fills in the Appearance panel gives only the fill
  the Color panel shows.
- Images, meshes, symbols and other objects without a fill or stroke of
  their own are left out of lists.
- A color outside the target space, such as a bright RGB green in CMYK, is
  given as the nearest values in range.
- The Color panel can show CMYK with decimals; Color Copy rounds to whole
  percentages.
- A shortcut setting is read when Illustrator starts. It needs Ctrl
  (Command on macOS) and one letter or digit; other combinations are
  ignored and noted in the log.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| The menu items are greyed | No document is open, or Color Copy is off | Open a document; switch Color Copy on |
| Nothing is pasted, and an alert sounded | Nothing was selected, or the paint is None | Select an object with a fill or stroke |
| An alert sounds and the log says the clipboard is held | Another program kept the clipboard busy | Try again; close clipboard tools that hold it |
| A color is missing from a list | It was a pattern, or a repeat | Switch on List patterns by name, or Leave out repeats off |
| A shortcut setting does nothing | It is read at startup, or the keys are not allowed | Restart Illustrator; use Ctrl (Command) and a letter or digit |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

- On Windows, lists are copied with Windows line breaks, so they paste as
  separate lines everywhere.
- On macOS, the shortcut settings use Command where Windows uses Ctrl, and
  Ctrl means the Control key. macOS has not been tested yet; until it is,
  treat it as a preview.
