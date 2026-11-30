# Swatch Guard

Applying a gradient or a pattern from a CC Library, or a swatch from a
swatch library's panel, adds a swatch for it to the document, every time,
so the Swatches panel fills up with `Gradients 1`, `Patterns 1` and every
library swatch you tried but never meant to keep. Swatch Guard moves those
swatches into a swatch group of their own, or removes them, and never
touches swatches you added on purpose. Also as a
[quickstart](swatch-guard_quickstart.md) and a
[cheatsheet](swatch-guard_cheatsheet.md).

## What It Does

In `Untitled-1.ai`, select a shape and click a gradient in the Libraries
panel. The shape takes the gradient, and a moment later its swatch moves
into a group named **Swatch Guard** at the bottom of the Swatches panel.
The shape keeps its gradient. One **Edit > Undo** takes back both the
gradient and the move.

Swatch libraries work the same way. Open one with **Window > Swatch
Libraries**, for example **Patterns > Dither** or **Gradients > Metallic**,
select a shape, and click patterns or gradients in its panel one after
another: the shape takes each, and each swatch moves into the group.

Swatches you make yourself stay where you put them: the New Swatch button,
dragging a color into the panel, a swatch dragged from a swatch library
into the Swatches panel, Add Used Colors, Make Pattern, pasting art from
another document, Recolor Artwork and the Color Guide.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Swatch Guard** in the list.
3. Switch it on.

Swatch Guard starts off, because it changes documents and watches where
you click inside Illustrator. It tells the Libraries panel by the kind of
window it is, which Illustrator does not document, so on an Illustrator
version it has not been tested with it waits for your OK on its page before
it starts.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| With a swatch a library item added | Move it into a swatch group | Move it into a swatch group, Remove it | What happens to such a swatch |
| Group name | Swatch Guard | Up to 64 characters | The group the swatches move into |
| Gradients | On | On, Off | Look after gradient swatches |
| Patterns | On | On, Off | Look after pattern swatches; the pattern stays defined while art uses it |
| Process and global colors | On | On, Off | Look after color swatches |
| Spot colors | Off | On, Off | Look after spot colors too |
| Never touch swatches named | None | Up to 50 names, `*` for any run of characters | For example `Brand *` |
| Never touch swatches in these groups | None | Up to 50 group names | Swatches in these groups always stay |
| Time after a panel click (Advanced) | 1500 ms | 300 to 5000 ms | How long after a click in the Libraries panel or a swatch library's panel a new swatch counts as its doing |

Below the settings, the page shows **Clean Now** and **Recent cleanups**;
Window > PowerToys > Swatch Guard > Clean Now… opens the page with Clean
Now in view.

## How It Works

No swatch says where it came from, so Swatch Guard looks at what happened
just before a swatch appeared. A new swatch counts as a library's when all
of these hold:

- the last click before it was in a library's panel: either an HTML panel,
  which is what the Libraries panel is, or one of Illustrator's own panels
  while a swatch library open in a panel holds a swatch of the same name
  and kind and some art is selected;
- it came within the time after that click (1.5 seconds);
- no command such as Paste, Place or Make Pattern ran in between;
- the selection is painted with it afterwards.

Anything else is kept. Swatch Guard keeps a list of each open document's
swatches from when the document opens or comes forward, and compares the
list after each change. It reads the list a moment after the change, never
while Illustrator is still making it.

Moving a swatch into the group or removing it leaves the art as it was:
art keeps its colors, gradients and patterns. A global color that is
removed stays defined, so art painted with it stays linked to it.

Clean Now is for swatches that were there before Swatch Guard was on. It
lists the front document's swatches named the way a CC Library names them
(`Gradients 1`, `Patterns 2`, `Colors 3`), all checked; uncheck any you made
on purpose and press the button under the list. Swatches from a swatch
library keep that library's own names, so Clean Now cannot pick them out.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Window > PowerToys > Swatch Guard > Clean Now… | None | Opens Swatch Guard's page with the swatches to look through |
| Window > PowerToys > Swatch Guard > Undo Last Cleanup | None | Brings back what the last cleanup in the front document moved or removed |
| Window > PowerToys > Swatch Guard > Trust Current Swatches | None | Everything in the front document counts as yours from now on |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**.

## Edge Cases and Limits

- A color clicked onto art in Illustrator 2026, from a CC Library or a
  swatch library such as Earthtone, adds no swatch at all, so there is
  nothing to clean up. Gradients and patterns do add one.
- Other extensions' HTML panels look the same as the Libraries panel. A
  swatch one of them adds and paints onto the selection right after a click
  is treated the same way. Add such names to **Never touch swatches
  named**.
- A swatch library's panel looks the same as Illustrator's other panels,
  so Swatch Guard tells it by what it holds. A swatch you add yourself
  right after a click in another panel, while an open swatch library holds
  one of the same name and kind and the selection is painted with it, is
  treated the same way. Add such names to **Never touch swatches named**.
- With nothing selected, clicking a swatch library's swatch adds no swatch;
  dragging it into the Swatches panel then does, and that one stays.
- Spot colors stay unless you turn on **Spot colors**: removing a spot color
  that art uses turns that art into process color and changes separations.
- An unused pattern goes with its swatch when the swatch is removed, so
  Undo Last Cleanup cannot bring it back. Moving it into the group keeps it.
- Undo Last Cleanup works on cleanups made since Illustrator started. Older
  ones stay listed under Recent cleanups.
- Swatch Guard switched on with documents open starts from what each one
  holds then.
- Your own Undo and Redo never start a second cleanup.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| Library swatches still pile up | Swatch Guard is off, or General > Advanced > Let modules watch the mouse wheel and clicks is off | Switch both on; the page says when the second is off |
| A swatch you made moved into the group | It was added and painted onto the selection right after a click in an HTML panel, or with the same name as a swatch in an open swatch library | Run Undo Last Cleanup, and add its name to Never touch swatches named |
| A library swatch stayed | Its kind is not looked after, its name or group is one never to touch, or more than 1.5 seconds passed | Check the settings; Clean Now finds a CC Library's later |
| A swatch library's swatches stay, every time | Illustrator did not hand over its swatch libraries; the log says so once | Report it with the log; meanwhile delete them by hand |
| Clean Now lists nothing | No swatch in the front document is named like a library's | Nothing to do |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS.

## Windows and macOS Notes

On macOS, Swatch Guard cannot yet tell the Libraries panel or a swatch
library's panel from other windows, so it moves or removes nothing on its
own there; Clean Now works the same on both. The menus are under
**Window > PowerToys** on both.
