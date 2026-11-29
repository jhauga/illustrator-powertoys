# S2: Menu Command Enumeration and Execution

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. The 95% bar
for running commands is not met and its fallback is taken, adjusted by the
data; default shortcuts hold; the palette window does not open fast enough
and is kept loaded instead.

## Question

Can the plug-in list Illustrator's native menu commands with names and menu
paths, know whether each is enabled, and run them? Does a default shortcut
set with `SetItemCmd` on our own items work and survive the person's
shortcut set? How fast does a CEP palette window open?

## Method

1. The probe dumped every item `AIMenuSuite` enumerates: name, text, group,
   command key and modifiers, enabled and checked.
2. `drivers/S2-catalog.mjs` built a draft `menu-commands.json` from the
   SDK's `AIMenuCommandString.h` (521 `executeMenuCommand` ids with menu
   paths); `AICommandManagerSuite` gave each its command id and label.
3. `drivers/S2-sweep.ps1`, in an Illustrator of its own with a scratch
   document and a selection, ran each id three ways: `executeMenuCommand`
   through COM, `AIMenuSuite::InvokeMenuAction` from C++, and action
   playback of `adobe_commandManager`. A watchdog pictured and cancelled any
   dialog after 5 s. Commands that reach Photoshop effects were skipped after
   the first ones hung.
4. Three probe items asked for default keys with `SetItemCmd` (two in our
   submenu, one in the Preferences group). The sitting checked the menus,
   pressed the keys (the probe logs the modifiers held), read the Keyboard
   Shortcuts dialog for Illustrator Defaults and for the owner's own set,
   and pressed them again after a restart.
5. The core opened the probe's palette window 50 times as `Modeless` and
   50 times as `ModalDialog`, timing open to the page's first request.
6. `drivers/S2-hide.ps1` kept the modeless window loaded and timed showing
   it again after `ShowWindow(SW_HIDE)` (below).
7. `drivers/S2-shortcuts.mjs` checked candidate keys against Illustrator's
   default set and the system's reserved keys (D9).

## Data

### Enumeration

- `AIMenuSuite` lists about 800 items, native ones included, each with its
  menu group, text (with the shortcut after a tab) and enabled state. 117
  items read as disabled with a document open.
- All 521 catalog ids resolve to a command id; 435 have a label. Labels
  carry no "…", so dialog commands cannot be told by their title.

### Running

| Way | Tried with a document | Opened a dialog | Ran, of the rest |
| --- | --- | --- | --- |
| `InvokeMenuAction` (C++) | 378 | 115 | 222 of 263 (84.4%) |
| Action playback | 377 | 170 | 153 of 207 (73.9%) |
| `executeMenuCommand` (COM) | 430 | 114 | 219 of 316 (69.3%) |

- `InvokeMenuAction`'s failures: 38 ids with no command-manager entry
  (image tracing, its view modes, Live Paint, text and composite font
  commands), which `executeMenuCommand` also refused in that context
  ("Error 1200"); a command that is not available alerts in action
  playback.
- `executeMenuCommand` hung on 51 commands whose windows the watchdog did not
  recognize as dialogs, the Photoshop effects (Filter Gallery) among them.
- 18 crashes during the sweep, all inside Illustrator (17 in
  `Illustrator.exe`, 1 in `IllustratorUI.aip`), mostly while a dialog was
  being closed from outside.

### Default shortcuts

| Item | Shown in the menu | Ran from its keys | Keyboard Shortcuts dialog, both sets | After a restart |
| --- | --- | --- | --- | --- |
| A, submenu, Ctrl+Alt+Shift+9 | yes | yes | listed with its key | yes |
| B, submenu, Ctrl+Shift+2 | yes | yes | listed with its key | yes |
| C, Preferences group, Ctrl+Alt+Shift+0 | yes | yes | listed with its key | yes |

### Palette window

| Type | Opens | First | Median | p95 | Fastest |
| --- | --- | --- | --- | --- | --- |
| `Modeless` | 50 | 802 ms | 1202 ms | 2707 ms | 363 ms |
| `ModalDialog` | 50 | 451 ms | 394 ms | 429 ms | 357 ms |

The page's own script was ready 29 ms (modeless) and 161 ms (modal) after
it loaded; the rest is CEP creating the window. PlugPlug exports no call to
hide or show an extension window.

### Palette window, kept loaded

A modeless extension window is an ordinary top-level window of class
`PLUGPLUG_UI_NATIVE_WINDOW_CLASS_NAME` (untitled for the probe's palette,
titled for PowerToys Settings), so the core can hide it and show it again
with `ShowWindow` (`orderOut:` and `makeKeyAndOrderFront:` on macOS) while
the page stays loaded. `drivers/S2-hide.ps1` was to time the first frame
after each show through the window's debugging port; in both runs the port
never answered (no CEP debugging port listened at all in that session), so
the time is not measured yet.

### Free keys (D9)

Free in Illustrator's default set and not reserved by the system:
Ctrl+Shift+2, Ctrl+Alt+1, Ctrl+Alt+9, Ctrl+Shift+9, Ctrl+Alt+Shift+9,
Ctrl+Alt+Shift+0, Ctrl+Alt+Shift+X, Ctrl+Alt+Shift+Q and
Ctrl+Shift+Alt+Space. Taken: Ctrl+Shift+K, Ctrl+Alt+P, Ctrl+Shift+Alt+P,
Ctrl+Alt+Shift+K, Ctrl+Shift+1, Ctrl+Alt+2, Ctrl+Alt+Shift+C, Ctrl+Alt+Q,
Ctrl+Shift+Y and Ctrl+Alt+Y.

## Answer

- **Listing**: yes, from two sources: the catalog for native commands (ids,
  paths, labels) and `AIMenuSuite` for every item's text, shortcut and
  enabled state, plug-in items included.
- **Running**: 84.4% of the commands that open no dialog ran through
  `InvokeMenuAction`; the rest need a context the sweep did not have, or
  have no command-manager entry. Below the 95% bar.
- **Shortcuts**: `SetItemCmd` defaults hold everywhere tested.
- **Palette**: no CEP window type opens under 150 ms.
- **D9**: Ctrl+Alt+Shift+Q for the Command Palette. The Space combinations
  are free in the shortcut set but held by Illustrator's spring-loaded zoom
  tools, and the digits are hard to remember.

## Design Changed

- Command Palette (`docs/command-palette.md`): native commands come from the catalog
  only, run with `InvokeMenuAction` and, for ids without a command-manager
  entry, `executeMenuCommand`. The palette shows a command as unavailable
  when its menu item reads disabled (P12 checks the state is current when
  read outside an open menu) and reports a failure without retrying.
  Plug-in items come from `AIMenuSuite`. The `shortcut` default is
  Ctrl+Alt+Shift+Q.
- The palette window (S2's fallback): `Modeless`, opened once when the
  module starts and then kept loaded; the shortcut shows it and Esc or
  running a command hides it, through a `Platform` call that hides and
  shows a window by handle. P12 measures show to first frame from inside
  the page (a bridge request on `visibilitychange`); if that is not under
  150 ms, the native window in `core/platform` (a TODO item) comes next.
- Every `keyCombo` default is applied with `SetItemCmd` (Color Copy keeps
  none by default).

## Fallback

The catalog-only fallback, with `InvokeMenuAction` first because it ran
more commands than `executeMenuCommand`; for the palette, the "keep it
loaded and hidden" fallback. The `shortcut` settings work as designed, so
the "instructions only" fallback is not needed.
