# Color Copy Cheatsheet

The most needed first. The [full guide](color-copy.md) explains each item.

## Settings and Defaults

| Setting | Default | Range or choices |
| --- | --- | --- |
| Format for Copy Fill and Copy Stroke | HEX | HEX, RGB, CMYK, HSL, CSS custom property |
| HEX in capitals | On | On, Off |
| Start HEX with # | On | On, Off |
| RGB style | `rgb(26, 43, 60)` | `rgb(26, 43, 60)`, `26, 43, 60` |
| CMYK style | `cmyk(10%, 20%, 30%, 0%)` | `cmyk(10%, 20%, 30%, 0%)`, `C10 M20 Y30 K0` |
| Value in CSS | HEX | HEX, rgb(), hsl() |
| Add swatch names | Off | On, Off |
| Several colors | One per line | One per line, Separated by commas, A JSON list |
| Leave out repeats | On | On, Off |
| List patterns by name (Advanced) | Off | On, Off |
| Copy Fill shortcut, Copy Stroke shortcut (Advanced) | None | Ctrl (Command) and a letter or digit |

| Format | Gives |
| --- | --- |
| HEX | `#1A2B3C` |
| RGB | `rgb(26, 43, 60)` |
| CMYK | `cmyk(10%, 20%, 30%, 0%)` |
| HSL | `hsl(210, 40%, 17%)` |
| CSS | `--brand-blue: #1A2B3C;`, or `--color-1: #1A2B3C;` without a swatch name |

## Menus

| Menu item | What it does |
| --- | --- |
| Edit > Copy Color > Copy Fill | The fill, in the chosen format |
| Edit > Copy Color > Copy Stroke | The stroke, in the chosen format |
| Edit > Copy Color > Copy Fill As > HEX, RGB, CMYK, HSL, CSS | The fill, in that format |
| Edit > Copy Color > Copy Stroke As > HEX, RGB, CMYK, HSL, CSS | The stroke, in that format |

## Shortcuts

| Shortcut | What it does |
| --- | --- |
| None by default | Assign one in **Edit > Keyboard Shortcuts**, or in the two shortcut settings |

## Files and Folders

| What | Windows | macOS |
| --- | --- | --- |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |
