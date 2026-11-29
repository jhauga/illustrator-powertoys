# Swatch Guard: Manual Checklist

Run with Illustrator 30.x, Swatch Guard on with its defaults, a document
`Untitled-1.ai` with a rectangle, the Swatches and Libraries panels open,
and a CC Library holding a color, a gradient and a pattern. Record each
result as pass, fail, or not run, with a note for every fail. Rows marked
"auto" are also checked by `swatch-guard.jsx`, with the panel click stood in
for by `test.pointer`.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Select the rectangle and click the library's gradient | The rectangle takes it; its swatch moves into the Swatch Guard group within a second | | | auto |
| 2 | Press Ctrl+Z (Cmd+Z) once | The gradient and the move are both taken back | | | auto |
| 3 | Click the library's pattern | Its swatch moves into the group; the rectangle keeps the pattern | | | |
| 4 | Click the library's color | The rectangle takes it; no swatch is added at all | | | |
| 5 | Drag the library's color onto the rectangle | Note what is added, and whether it moves into the group | | | |
| 6 | New Swatch button, Panel menu > New Swatch, a color dragged from the Color panel | Each new swatch stays where it was added | | | auto |
| 7 | Add Used Colors; Object > Pattern > Make; art dragged into the Swatches panel | Every new swatch stays | | | |
| 8 | Paste art with a global color from another document | Its global stays | | | |
| 9 | Recolor Artwork, save a color group; Color Guide, save a group | The groups stay | | | |
| 10 | Window > PowerToys > Swatch Guard > Undo Last Cleanup | The last cleaned-up swatch is back out of the group, and the empty group goes | | | auto |
| 11 | Choose Remove it, then apply a library gradient | Its swatch is removed; the rectangle keeps the gradient | | | auto |
| 12 | Undo Last Cleanup | The removed swatch is back, with the same gradient | | | auto |
| 13 | Add `Brand *` to the allowlist; apply a library gradient named `Brand Sky` | It stays | | | auto |
| 14 | Window > PowerToys > Swatch Guard > Clean Now… | PowerToys Settings opens on Swatch Guard with Clean Now in view, listing `Gradients 1`-style names, all checked | | | |
| 15 | Uncheck one and press the button | Only the checked ones move; Recent cleanups shows the cleanup | | | auto |
| 16 | Switch a second document forward, apply a library gradient there | Only that document's new swatch moves | | | |
| 17 | Switch Swatch Guard on with a document open that already has `Gradients 1` | Nothing moves until you use Clean Now | | | |
| 18 | Turn off General > Advanced > Let modules watch the mouse wheel and clicks, then on again | Swatch Guard's page warns, and a library gradient's swatch stays; with the setting on again, the warning goes within a second | | | |
| 19 | Save, close and reopen the document | The Swatch Guard group and its swatches are still there; nothing moves on open | | | |
