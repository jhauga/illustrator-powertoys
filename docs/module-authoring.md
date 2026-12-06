# Writing a Module

A module is one folder under `modules/`. Adding one never means editing
another module, and rarely means editing the core: the build, the settings
window, the CEP manifest and the docs index all read the module's own
`module.json`. This page covers the manifest, the C++ interface, the
services the core gives a module, the steps to add one, and the rules every
module keeps.

[![How PowerToys fits together: modules ask the core; the core reaches Illustrator's SDK, the system, the CEP windows through the bridge, and your files](assets/diagrams/architecture.svg)](assets/diagrams/architecture.svg)

## The Folder

```text
modules/<id>/
  module.json                 the manifest and the settings schema
  native/<Name>Module.cpp     host side: Register, Enable, Disable
  native/logic/               rules that need no SDK, unit-tested
  ui/                         optional: a panel or window
  data/                       optional: catalogs, rule tables
  module.cmake                optional: build steps of its own, such as data
                              made from the SDK
  tests/native/               Catch2 tests for native/logic
  tests/integration/          optional: scenarios run in Illustrator
  tests/manual.md             the manual checklist
```

`modules/_template/` is a working example of all of it, with one setting of
every type. It is built into test builds only.

## The Manifest

```json
{
  "id": "brand-guard",
  "name": "Brand Guard",
  "summary": "Keeps the Brand Blue swatch in every new document.",
  "stability": "experimental",
  "unofficial": false,
  "defaultEnabled": false,
  "settingsVersion": 1,
  "testedHosts": ["30.x"],
  "docs": "brand-guard",
  "settings": [
    { "key": "swatchName", "type": "string", "label": "Swatch name",
      "maxLength": 64, "default": "Brand Blue" }
  ],
  "ui": { "extensions": [] }
}
```

| Field | Meaning |
| --- | --- |
| `id` | Kebab-case and permanent: it is the settings key, the prefix of every menu item, method and event |
| `stability` | `stable` or `experimental` |
| `unofficial` | `true` when the module uses techniques Illustrator does not document; on a newer, untested Illustrator it then waits for the person's OK |
| `defaultEnabled` | Whether it starts on; modules that change documents, write files or watch input start off |
| `settingsVersion` | Raised when stored settings need `MigrateSettings` |
| `testedHosts` | Illustrator versions it was tested with, such as `"30.x"` |
| `docs` | The slug of its pages on the documentation site |
| `ui.extensions` | CEP windows it adds: `id`, `type`, `main`, `menu` and sizes |
| `ui.settingsPage` | Optional: a page of its own below its settings form, as a path under `ui/`, such as `my-module/settings-page.js` |

### Settings Types

The settings window builds the module's page from this list, and the core
checks every value against it before saving.

| `type` | Fields | Control |
| --- | --- | --- |
| `boolean` | `default` | Switch |
| `integer`, `number` | `min`, `max`, `step`, `unit`, `default` | Slider with a number box |
| `enum` | `options[{value, label}]`, `control: radio or select`, `default` | Option buttons or a list |
| `string` | `maxLength`, `pattern`, `default` | Text box |
| `stringList` | `itemPattern`, `maxItems`, `default` | List with Add and Remove |
| `path` | `kind: folder`, `default` (may start with `{documents}`) | Folder box with Choose… |
| `keyCombo` | `modifiersOnly`, `requireKey`, `default` (key names) | Key box |
| `color` | `default` (`#RRGGBB`) | Swatch and hex box |

Any entry may also carry `help` (one line under the label), `visibleWhen`
(`{"mode": "fancy"}` or `{"mode": ["a", "b"]}`), `advanced: true` (under
Advanced) and `experimental: true` (shown only with Show experimental
settings on). Folder values are stored as full paths with no `.` or `..`
parts; key names are `Ctrl`, `Shift`, `Alt`, `Cmd`, `A` to `Z`, `0` to `9`,
`F1` to `F24` and the named keys.

## The C++ Interface

```cpp
#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

class BrandGuardModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override;  // once, at startup
    void Enable(ipt::ModuleContext& ctx) override;    // start working
    void Disable(ipt::ModuleContext& ctx) override;   // stop, leave no trace
    void OnSettingsChanged(ipt::ModuleContext& ctx, const ipt::Settings& now,
                           const ipt::Settings& before) override;
    nlohmann::json MigrateSettings(int fromVersion, nlohmann::json old) const override;
    void Shutdown(ipt::ModuleContext& ctx) override;  // Illustrator is quitting
};
IPT_REGISTER_MODULE(BrandGuardModule, "brand-guard")
```

- `Register` runs whether the module is on or not. Menus, notifier
  subscriptions and bridge methods are accepted only now, because
  Illustrator takes menu items and notifiers only while it starts.
- Handlers given in `Register` run only while the module is on, inside an
  app context, with exceptions caught. A module that throws three times in a
  minute is stopped for the session and shown as "Stopped after errors".
- `Disable` removes everything the module left in open documents and in the
  process. Its menu items stay in the menu, greyed.

## The Context

| Call | Gives |
| --- | --- |
| `ctx.Info()` | The parsed manifest |
| `ctx.Settings()` | Current, validated values: `Get<int>("key")` |
| `ctx.State()` | This module's part of `state.json`: `Get<T>`, `Set`, `Erase` |
| `ctx.Log()` | Log lines under the module's id |
| `ctx.Status()` | Ok, warning or error with a message, shown on the module's page |
| `ctx.Menus()` | `Add({id, anchor, label, submenu, run, update, defaultShortcut})`; `RunItem(id)` runs any module's item, as choosing it would |
| `ctx.Notifiers()` | `Subscribe(ipt::notifiers::LayerSet, fn)` |
| `ctx.Tasks()` | `Defer`, `After`, `Debounce`, `Every`, `Cancel`; all cancelled on Disable; `Soon(ms, fn)` keeps time from the event loop, for work that must not wait on Illustrator's idle timer, which slows to seconds while Illustrator is in the background; an edit made in it is one undo step of its own, as for a panel's click |
| `ctx.Edits()` | `Run(label, fn, mode)` and `Defer(label, fn, mode)` |
| `ctx.Docs()` | `Active()`, `All()`, `IdOf`, per-document `State<T>(id)`, decorative layers |
| `ctx.Bridge()` | `Handle(method, fn, shape, options)`, `Emit(topic, payload)`, `OpenWindow(id)`, `OpenSettings(page)`; a method runs in an app context that makes no undo step unless it edits through `ctx.Edits()` |
| `ctx.Host()` | SDK suites, the host version, the plug-in reference |
| `ctx.Platform()` | Known folders, opening a folder, creating folders, appending text, `SetClipboardText`, `Beep`; `ShowOwnWindow(title, show)`, `OwnWindowOpen`, `OwnWindowVisible` for a window of its own kept loaded |
| `ctx.Input()` | `OnWheel` and `OnPointerDown`, in the core's one input hook, with the kind of window under the pointer |

Menu items go under an anchor: `PreferencesGroup` (Edit > Preferences),
`PowerToysSubmenu` (Window > PowerToys) or `EditCopyColorSubmenu`
(Edit > Copy Color). `submenu` adds one level below it, by label.

Input handlers run inside the hook, on the main thread and outside any
Illustrator context: they must not call the SDK, allocate, log or block.
Keep what they need at hand from `Enable` and `OnSettingsChanged`, and
return. The hook is installed only while a module that asked for it is on
and General > Advanced > Let modules watch the mouse wheel and clicks is on.

A `Notice` tells a handler whether the change was the module's own edit
(`selfInflicted`) or came during the person's Undo or Redo (`duringUndo`).
Ignore both before editing in response. Another module's edit is not your
own: it comes as a change like the person's.

A notifier handler notes what happened and schedules the rest with
`ctx.Tasks().Debounce`; it never reads the document (layers, art,
swatches) or edits it. Document notifiers also come while Illustrator is
still making a new document, and reading its layers there made a fault in
Illustrator's scripting far more likely.

### Document Edits

Every change to a document goes through `ctx.Edits()`:

| `UndoMode` | Inside a deferred edit |
| --- | --- |
| `Normal` | An undo step of its own, named by the label |
| `MergeWithUser` | Joined to the step before it: one Undo takes back both |
| `Silent` | Never undone on its own, and lost to Redo: for housekeeping only. A document that was clean stays clean |

- Never edit inside a notifier callback. `Run` called there defers itself;
  call `Defer` and the edit runs at the next idle moment, in an undo context
  of its own.
- Move layers with `AIArtSuite::ReorderArt` on their layer group; deleting
  and re-inserting them in response to layer changes crashed Illustrator.
- Make deferred edits safe to repeat: a script's `app.undo()` gives no
  undo signal, so a repair can be asked for twice.

### Decorative Layers

A layer the person did not make (an end marker, say) is marked with
`ctx.Docs().MarkDecorative(layer)`. The Custom Layers Panel hides such
layers, and when a document opens while their module is off the core
removes the empty ones and untags those that hold artwork. When art lands in
one, call `ClearDecorative(layer)`: it is the person's layer now.

### Bridge Methods

Methods are named `<id>.<name>` and take params checked against a shape:

```cpp
ctx.Bridge().Handle("brand-guard.check",
    [this](const nlohmann::json& p) { return Check(p.at("document").get<int>()); },
    { { "document", "integer" }, { "verbose?", "boolean" } });
```

Throw `ipt::MethodError("invalid", "message", "path")` to answer with an
error. Mark a method that returns large results `{ .bulk = true }`; the
window then sends it over the script transport, which carries a megabyte
five times faster. Every request and answer stays under 4 MB; send large
data in pages.

### Data Made From the SDK

Nothing from Adobe's SDK goes into the repository, data taken from its
headers included. A module that needs such data makes it at build time in
its `module.cmake`, which `CMakeLists.txt` includes inside the plug-in
target, where `AI_SDK_ROOT` is known, and adds the generated source with
`target_sources(IllustratorPowerToys PRIVATE ...)`. The Command Palette's
catalog of Illustrator's commands is made that way from
`AIMenuCommandString.h`.

### A Window Kept Loaded

CEP takes a second or more to make a window, and has no call to hide one.
A window that must come up at once, as the Command Palette does, is opened
the first time it is needed (`ctx.Bridge().OpenWindow`), then hidden and
shown by its title with `ctx.Platform().ShowOwnWindow`. Its title is the
`menu` text of its `ui.extensions` entry. Do not open it at startup: a CEP
window that stays open all session is one Illustrator has hung with.

A window CEP shows again does not give its page the keyboard, so on
Windows `ShowOwnWindow` clicks the page's top-left corner, as a person
would: keep that corner clear of controls, and keep the focus where it
belongs through clicks on the rest of the page. A page that hides itself
when it loses the focus should wait a moment first, since CEP moves the
focus about inside the window while it shows it.

### A Docked Panel and the Keyboard

A panel docked in Illustrator's window keeps no keyboard after a choice
from its menu: its page can focus a field, but what is typed still goes to
Illustrator's shortcuts. A page that needs typing then, as Power Rename's
sheet does, asks the core with its own place on the screen in physical
pixels:

```js
const d = window.devicePixelRatio || 1, px = (n) => Math.round(n * d);
if (!document.hasFocus()) {
  request("core.focusPage", { left: px(screenX), top: px(screenY), width: px(innerWidth), height: px(innerHeight) });
}
```

On Windows the core finds the page among those shown by its size, then
its position (which CEF can report from before the panel was docked), and
clicks its top-left corner, as `ShowOwnWindow` does, answering
`{ focused }`. A panel behind another tab of its dock is not shown, so the
answer is then `false`. Keep that corner clear of controls, and cancel a
`mousedown` there so the field keeps the focus. On macOS it answers
`false` for now.

### A Settings Page of Its Own

When the generated form is not enough, `ui.settingsPage` names an ES
module under `ui/` that exports `render(container, api)`. PowerToys
Settings draws it below the module's form, and draws it again, into a new
container, every time the window renders, so keep what it shows in the
module's own variables and fetch only when something changed. `api` has:

| Member | What it is |
| --- | --- |
| `api.module` | The module's id |
| `api.settings` | Its settings as they are now |
| `api.request(method, params)` | A bridge request, answered as a promise |
| `api.on(topic, fn)` | An event; it ends when the page is drawn again |

`ctx.Bridge().OpenSettings("<id>")` opens the window on the module's page,
from a menu item, say; a window already open goes there at once.

## Adding a Module, Step by Step

1. Copy `modules/_template/` to `modules/<new-id>/`.
2. Edit `module.json`: id, name, summary, `defaultEnabled`, `testedHosts`,
   `docs`, and the settings with their defaults.
3. Rename the class in `native/TemplateModule.cpp` and set
   `IPT_REGISTER_MODULE(NewModule, "<new-id>")`.
4. Implement `Register`, `Enable` and `Disable`. Put rules that need no SDK
   in `native/logic/` and test them in `tests/native/`.
5. A panel or window, only if needed: a folder under `ui/` and an entry in
   `ui.extensions`; `tools/gen-manifest.mjs` adds it to the CEP manifest,
   and gives a `Panel` PowerToys' icon for Illustrator's docks.
6. Docs: copy `docs/_templates/` to `docs/<slug>.md`,
   `docs/<slug>_quickstart.md` and `docs/<slug>_cheatsheet.md`, then run
   `node tools/gen-docs.mjs` to add the module to the tables and the menu.
7. Tests: `tests/manual.md`, and scenarios in `tests/integration/` where
   they fit. A scenario adds or opens the next document before it closes
   the last one, and closes documents late in a step where it can:
   Illustrator's scripting can fault when the last document closes and
   another comes in the same script call, with or without PowerToys.
8. Configure and build; the new folder is found on its own. Run `ctest` and
   `node --test "tests/ui/*.test.mjs" "tests/tools/*.test.mjs"`.
9. Add a `CHANGELOG.md` line under the release being built, and a `TODO.md`
   section for the module's remaining work.

## Rules a Module Keeps

- Include only `core/include/ipt/` and its own folder, never another module.
- Talk to other modules only through the core's conventions and events.
- Leave no trace after `Disable`.
- Never block Illustrator for more than 50 ms in one step; split long work
  across idle moments with `ctx.Tasks()`.
- Never show a modal alert from a notifier or a timer: write to the log and
  set `ctx.Status()`.

## Performance Budgets

What PowerToys must stay under, on the Windows test machine, and what was
measured there for the first release. A change that misses one is a bug, and
a miss that stays is a `TODO.md` issue with the measured value.

| Budget | Target | Measured | Where |
| --- | --- | --- | --- |
| Custom Layers Panel first load, 1,000 layers closed | under 150 ms | 44 ms | `custom-layers-panel.mjs` |
| Open a 10,000-object layer, first page shown | under 300 ms | 132 ms | `custom-layers-panel.mjs` |
| A change in the native panel shown in ours | under 200 ms | 65 to 76 ms after a rename | `custom-layers-panel.mjs`, manual |
| Selection sync, 1,000 selected | under 100 ms | 25 to 35 ms | `custom-layers-panel-selection.mjs` |
| Layers Bottom Cue check after a layer change, 1,000 layers | under 20 ms | 5.6 to 12 ms | `budgets.jsx` |
| Swatch Guard diff, 2,000 swatches | under 20 ms | 2.7 to 4.7 ms | `budgets.jsx` |
| Scroll Boost, each wheel event | under 50 microseconds | 4 to 6; 136 to 161 for the first over a window, a miss with its `TODO.md` issue | `budgets.jsx`, `wheel-cost.jsx` |
| Command Palette search, 2,000 commands | under 5 ms | about 0.5 ms | `command-palette-fuzzy.test.mjs` |
| Illustrator's start, time the plug-in adds | under 300 ms | 9 to 10 ms | `budgets.jsx` |

The large documents come from `tools/integration/fixtures/make-large-doc.jsx`,
and `perf-fixtures.mjs` (with `IPT_PERF=1`) checks the panel with 50,000 and
100,000 objects too.
