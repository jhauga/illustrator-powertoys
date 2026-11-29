# Scroll Boost

Long panels and lists in Illustrator scroll a few lines a notch, so
reaching the end of the Swatches panel or a long list of layers takes a lot
of wheel turning. Scroll Boost makes scrolling inside Illustrator faster,
while you hold a key or when you scroll fast, and leaves the system's mouse
settings and every other program alone. Also as a
[quickstart](scroll-boost_quickstart.md) and a
[cheatsheet](scroll-boost_cheatsheet.md).

## What It Does

Hold **Ctrl** and turn the wheel over the Layers panel: it scrolls twice as
far a notch. Let go and it scrolls as before. Over the document itself
nothing changes, unless you choose **Everywhere, the document too**.

With **When scrolling fast** instead, there is no key: slow scrolling stays
precise, and fast scrolling speeds up.

## Turning It On

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**).
2. Select **Scroll Boost** in the list.
3. Switch it on.

Scroll Boost starts off, because it watches the mouse wheel inside
Illustrator. It uses a technique Illustrator does not document, so on an
Illustrator version it has not been tested with it waits for your OK on its
page before it starts.

## Settings

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Speed multiplier | 2 x | 1 to 5 x, in quarter steps | How much farther a boosted notch goes |
| Boost | While keys are held | While keys are held, When scrolling fast | When scrolling is boosted |
| Keys | Ctrl | Any set of Ctrl, Shift, Alt (and Command on macOS) | Hold exactly these to boost |
| Hide the keys from the panel | On | On, Off | The panel scrolls as if no key were held |
| Boost from | 10 lines a second | 2 to 50 | The speed where boosting starts |
| Speeding up | Gradually, to full speed at twice that | Gradually, to full speed at twice that; All at once | How the boost grows past that speed |
| Where | Panels and lists, not the document | Panels and lists, not the document; Everywhere, the document too | Where boosting applies |
| Boost sideways scrolling too | On | On, Off | Tilt-wheel and sideways touchpad scrolling |

## How It Works

Each wheel event is seen inside Illustrator, before Illustrator acts on it,
and its distance is multiplied. Small movements from touchpads and smooth
wheels keep their fractions, so slow scrolling stays smooth. The window
under the pointer decides whether the boost applies: the document, a panel,
the Tools panel, a dialog. Menus and dialogs are never boosted.

**Keys** count as a set: Ctrl then Shift is the same as Shift then Ctrl,
and holding another key as well means no boost.

**Speed** is measured over about the last 0.15 seconds and starts from rest
after a pause of half a second, so at the default **Boost from** a single
notch is never boosted in that mode.

**On macOS**, a trackpad flick keeps the boost it began with until its
momentum ends, even if you let go of the key halfway.

Nothing outside Illustrator changes: the system's mouse speed and other
programs are untouched.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| None | | It works while switched on |

## Edge Cases and Limits

- **Illustrator's own gestures**: over the document on Windows, Ctrl with
  the wheel scrolls sideways and Alt with the wheel zooms. With **Where** set
  to Everywhere and **Hide the keys from the panel** on, Ctrl with the wheel
  becomes a boosted up-and-down scroll there instead.
- **Hide the keys** takes Ctrl and Shift off the wheel event. Alt is not
  part of a Windows wheel event, so it cannot be hidden, and a panel that
  reads the keyboard by itself may still see a key.
- **HTML panels are not reached**: the Libraries panel, the Custom Layers
  Panel and PowerToys' own windows scroll as before. The Custom Layers Panel
  has its own scroll speed setting.
- **The Layers panel alone** cannot be chosen: Illustrator's panels cannot be
  told apart from outside, so the boost applies to all of them.
- Only wheels with 120-a-notch steps and Windows precision touchpads have
  been measured.
- If the system refuses the hook, or the hook is switched off in General >
  Advanced, the module's page says so and scrolling is unchanged.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| Nothing is faster | The module is off, the keys are not exactly the ones set, or the pointer is over the document with "Panels and lists" chosen | Switch it on; check Keys and Where |
| "Waiting for your OK" | A newer Illustrator than it was tested with | Choose **Turn it on anyway** on its page, or wait for an update |
| "Scrolling is not boosted: the input hook is off" | Let modules watch the mouse wheel and clicks is off | Switch it on in General > Advanced |
| The Libraries panel is not faster | HTML panels are out of reach | None; use its own scrolling |
| Ctrl-wheel no longer scrolls sideways over the document | Everywhere with Hide the keys | Use Panels and lists, or turn Hide the keys off |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS. An updated
`window-classes.json` placed in the settings folder replaces the built-in
window rules, without a new version of PowerToys.

## Windows and macOS Notes

- On macOS, Control with scrolling is the system's Accessibility zoom when
  that is turned on (System Settings > Accessibility > Zoom), and the system
  acts on it before Illustrator does. Choose other keys there, such as
  Option.
- On macOS the window under the pointer is not yet known, so Where makes no
  difference there. macOS has not been tested yet; until it is, treat it as
  a preview.
