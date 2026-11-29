# Scroll Boost: Manual Checklist

Run with Illustrator 30.x, Scroll Boost on with its defaults, a document
`Untitled-1.ai`, and the Swatches panel open with a color book loaded so it
scrolls. Try a notched wheel and, where there is one, a touchpad. Record
each result as pass, fail, or not run, with a note for every fail. Rows
marked "auto" are also checked by `scroll-boost.jsx` with posted messages.

| # | Step | Expected | Windows | macOS | Auto |
| --- | --- | --- | --- | --- | --- |
| 1 | Turn the wheel over the Swatches panel | It scrolls as without the module | | | auto |
| 2 | Hold Ctrl and turn the wheel there | Twice as far a notch, and the panel scrolls plainly (no Ctrl effect) | | | auto |
| 3 | Hold Ctrl and Shift and turn the wheel | Not boosted: more keys than set | | | |
| 4 | Hold Ctrl over the document and turn the wheel | Illustrator's own Ctrl-wheel (sideways scroll on Windows); not boosted | | | auto |
| 5 | Set Where to Everywhere and repeat 4 | Boosted up-and-down scrolling | | | auto |
| 6 | Set Keys to Shift + Alt in the key box | Shown as `Shift + Alt` (`Shift + Option` on macOS); only that pair boosts | | | |
| 7 | Choose When scrolling fast; scroll slowly, then fast | Slow notches unchanged; fast scrolling speeds up gradually | | | |
| 8 | Same with All at once | Fast scrolling jumps straight to the multiplier | | | |
| 9 | Scroll a touchpad over the panel with Ctrl | Smooth, boosted, no lost small movements | | | |
| 10 | macOS: flick the trackpad with Ctrl, let go of Ctrl mid-flick | The momentum keeps its boost to the end | n/a | | |
| 11 | Scroll over the Libraries panel and PowerToys Settings | Not boosted (out of reach) | | | |
| 12 | Open a dialog with a scrolling list, scroll with Ctrl | Not boosted | | | |
| 13 | Scroll in another program while Illustrator runs | Unchanged | | | |
| 14 | Switch Scroll Boost off and repeat 2 | Not boosted; the log says the input hook was removed | | | auto |
| 15 | Turn off General > Advanced > Let modules watch the mouse wheel and clicks, switch Scroll Boost on; then turn the setting back on | Its page warns that the hook is off, and scrolling is unchanged; with the setting on again, the warning goes within a second | | | |
| 16 | macOS with Accessibility Zoom on: Control-scroll | The system zooms the screen (documented conflict) | n/a | | |
