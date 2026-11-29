# PowerToys Settings

One window for every module: switch each on or off, change its settings,
and see whether it is running. Illustrator's own Preferences dialog cannot
take new pages, so PowerToys adds a menu item there that opens this window.
Also as a [quickstart](powertoys-settings_quickstart.md) and a
[cheatsheet](powertoys-settings_cheatsheet.md).

![PowerToys Settings on Scroll Boost's page: a slider, choices, a key box and switches, each saved as it changes](assets/screens/settings-scroll-boost.png)

## What It Does

The window lists the modules on the left, each with a status dot that names
its state when you point at it. Selecting one shows its page on the right:
its name and summary, an on/off switch, its state in words, its settings,
**Reset to defaults** and **Open docs**. Some modules add a part of their
own below, such as Swatch Guard's **Clean Now** and **Recent cleanups**, and
a module's menu item can open the window right on its page. Above the list
sit **Welcome**, which shows every module with its switch, and **General**,
for PowerToys itself; **About** sits below.

Changes apply as they are made, as in Microsoft PowerToys. A switch, a
choice or a picked folder applies at once; typed text applies once typing
has stopped for about a third of a second. A value PowerToys refuses, such
as `9` where the limit is 5, stays in the box with the reason underneath,
and the setting keeps its last good value.

The first time the window opens it shows **Welcome**: every module with its
summary and switch, so the modules that start off are easy to find.
**Done** closes it for good; it stays in the list.

## Turning It On

PowerToys Settings is part of the core, so it is always available, even in
safe mode.

1. Open **Edit > Preferences > PowerToys Settings…** (on macOS,
   **Illustrator > Settings > PowerToys Settings…**), or
   **Window > PowerToys > Settings…**.
2. Select a module in the list.
3. Use the switch beside its name.

Color Copy, Command Palette and Custom Layers Panel start on. Layers Bottom
Cue, Swatch Guard, Scroll Boost and Snapshot Saver start off, since they
change documents, write files or watch the mouse.

## Settings

The **General** page holds these. The ones marked Advanced sit under
**Advanced** at the bottom of the page.

| Setting | Default | Range or choices | What it does |
| --- | --- | --- | --- |
| Theme | Follow Illustrator | Follow Illustrator, Light, Dark | The window's colors; Follow Illustrator matches its interface brightness and changes with it |
| Show the welcome page | On | On, Off | Opens the window on **Welcome** |
| Log detail (Advanced) | Normal | Errors only, Warnings, Normal, Everything | How much goes into the log |
| Show experimental settings (Advanced) | Off | On, Off | Shows settings marked Experimental in every module |
| Run unofficial modules on Illustrator versions they were not tested with (Advanced) | Off | On, Off | Skips the version check described under How It Works |
| Let modules watch the mouse wheel and clicks (Advanced) | On | On, Off | Off removes the one input hook PowerToys can put on Illustrator; Scroll Boost and Swatch Guard need it |

Each module's page lists its own settings, with the same kinds of control:

| Control | Used for |
| --- | --- |
| Switch | On or off |
| Slider and number box | Numbers; type in the box for an exact value |
| Option buttons or a list | One choice from a few |
| Text box | Names and labels |
| List with **Add** and **Remove** | Several names, such as `Brand *` |
| Folder box with **Choose…** | A folder; type a full path or pick one |
| Key box | Keys to hold or a shortcut: click it, press the keys, let go |
| Color swatch and hex box | A color such as `#1A2B3C` |

In a key box, **Esc** cancels and **Backspace** clears. Keys are shown in the
order pressed, such as `Shift + Ctrl`, but the order does not matter when
they are used.

## How It Works

**The settings file.** Everything is saved in one file per person, written
whole after each change and replaced in one step, so it is never half
written. Only the values that differ from the defaults matter; the rest come
from each module. Settings a newer version of PowerToys wrote are kept.

**Checked by the core.** The window sends each change to the PowerToys
plug-in, which checks it against the module's own rules before saving it.
The window shows the plug-in's reason when it refuses one. Folders are
stored as full paths: `c:/Users/you/Backups/` becomes
`C:\Users\you\Backups`, and a path such as `Backups` on its own is refused.

**An unreadable file** is renamed `settings.json.bad-<date>-<time>`, and
PowerToys starts from the defaults and says so in the log.

**Two Illustrator versions at once.** When Illustrator 2026 and 2027 are
both installed, they share the file. Each reads it again when it comes to
the front, if the other changed it.

**Module states.** Each module shows one of these:

| State | Meaning | What to do |
| --- | --- | --- |
| On | Running | |
| Off | Switched off | Switch it on |
| Off in safe mode | PowerToys started in safe mode | **Enable modules again** in the banner |
| Waiting for your OK | The module uses techniques Illustrator does not document, and this Illustrator version is newer than the ones it was tested with | **Turn it on anyway**, or wait for an update |
| Stopped after errors | It failed three times within a minute and was stopped for this session | **Try again**; the log has the errors |
| Could not start | It failed as Illustrator started, so it cannot run in this session | Restart Illustrator; the log has the reason |

**Safe mode.** PowerToys writes a small marker file as Illustrator starts and
removes it once Illustrator has been idle for ten seconds. If the marker is
still there at the next start, the last start did not finish, so this one
starts with every module off and a banner at the top of the window.
**Enable modules again** turns them back on. A file named `safe-mode` in the
settings folder, or the environment variable `IPT_SAFE_MODE=1`, starts in
safe mode on purpose.

**Layers a module adds.** Some modules add a layer you did not make, such as
an end marker. PowerToys tags each one. When a document opens while that
module is off, PowerToys removes its empty tagged layers and keeps any that
hold artwork as ordinary layers, without marking the document as changed.

## Menus and Shortcuts

| Menu item | Default shortcut | What it does |
| --- | --- | --- |
| Edit > Preferences > PowerToys Settings… | None | Opens the settings window |
| Window > PowerToys > Settings… | None | Opens the settings window |

Any menu item can take a shortcut in **Edit > Keyboard Shortcuts**.

## Edge Cases and Limits

- The window opens a moment after Illustrator has finished starting: its
  window system starts about 20 seconds later. Choosing the menu item
  earlier opens the window as soon as it can.
- If the window cannot reach the plug-in within two seconds, it says so and
  offers **Try again**. That usually means the plug-in is not installed for
  this Illustrator version.
- **Reset to defaults** resets the page you are on, not the other modules.
- A module that is switched off keeps its menu items in the menu, greyed.
- Menu items cannot be added after Illustrator has started, so a module
  added by an update appears after the next restart.

## Troubleshooting

| Symptom | Cause | Fix |
| --- | --- | --- |
| The menu item is missing | The plug-in is not installed for this Illustrator | Install it again, then restart Illustrator |
| "The PowerToys core is not answering" | The plug-in did not load, or is still starting | Wait a few seconds and choose **Try again** |
| Every module is off after a crash | Safe mode | Choose **Enable modules again** in the banner |
| A value goes back to what it was | It was refused; the reason is under the box | Enter a value within the range shown |
| A key box ignores a key | The key cannot be used there, such as the Windows key or a letter where only modifiers count | Read the hint under the box |

Logs are in `%LOCALAPPDATA%\illustrator-powertoys\logs\` on Windows and
`~/Library/Logs/illustrator-powertoys/` on macOS. **About** has buttons that
open the logs folder and the settings folder.

## Windows and macOS Notes

- The Preferences item is under **Edit > Preferences** on Windows and
  **Illustrator > Settings** on macOS.
- Key names follow the system: on macOS, Ctrl shows as Control, Alt as
  Option, and the Command key as Command. Saved settings use the same names
  on both systems.
- The folder chooser is the system's own.
- macOS has not been tested yet; until it is, treat it as a preview.
