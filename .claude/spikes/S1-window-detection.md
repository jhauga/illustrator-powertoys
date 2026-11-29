# S1: Window Detection Under the Pointer

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. The canvas
passes; the Layers panel and the Libraries panel do not, and their fallbacks
are in effect. The macOS half waits on a Mac (D11).

## Question

For a wheel event or a click, can the core tell which of these it is over:
the document canvas, the Layers panel, the CC Libraries panel, the Swatches
panel, another native panel, a CEP panel, a dialog? Reliably, docked and
floating, collapsed to icons, in other workspaces, with tiled documents,
after a restart? Do wheel events over CEP panels pass through Illustrator's
own event loop at all?

## Method

1. The probe (`native/InputProbeWin.cpp`) installs a `WH_GETMESSAGE` hook on
   Illustrator's main thread and logs every `WM_MOUSEWHEEL` and button-down:
   the message's window and the window under the pointer, each with its
   ancestors up to the top level (class, text, rectangle, style, process).
2. The sitting of 11-29-26 went through 17 targets (`SITTING.md`, Part 2),
   naming each with "S1: Next step" before three wheel notches up, three
   down, and one click on an empty part. The agent drove it, at the owner's
   choice, with injected input (`drivers/desk/desk.ps1`), in an Illustrator
   it started; wheel notches were 120 each.
3. The log was grouped by step and by the class chain under the pointer.

## Data

| Step | Target | Wheel messages seen | Chain under the pointer (window first) |
| --- | --- | --- | --- |
| 1 | Canvas, one document | 6 of 6 | `DroverLord - Window Class` < view < `OWL.Document` < `OWL.TabGroup` < `OWL.TabPane` < `OWL.Dock` < `illustrator` |
| 2 | Canvas, two tiled | 12 of 12 | the same, for each document |
| 3 | Layers, docked | 6 of 6 | view < `OWL.Palette` < `OWL.TabGroup` < `OWL.TabPane` < `OWL.Dock` < `illustrator` |
| 4 | Layers, floating | 6 of 6 | view < `OWL.Palette` < ... < `OWL.Dock` (top level) |
| 5 | Layers, from a dock collapsed to icons | 6 of 6 | view < `OWL.Palette` < `OWL.TabGroup` < `OWL.FrameDrawer` |
| 6, 7 | Swatches, docked and floating | 6 of 6 each | as Layers |
| 8, 9 | Libraries, docked and floating | 0 of 6 each | `Chrome_RenderWidgetHostHWND` < `Chrome_WidgetWin_0` < `CefBrowserWindow` < (a class named by a GUID) < view < `OWL.Palette` < ... |
| 10, 11 | Properties, Color | 6 of 6 each | as Layers |
| 12 | PowerToys Settings window | 0 of 6 | `Chrome_RenderWidgetHostHWND` < ... < `CefBrowserWindow` < (GUID class) < `PLUGPLUG_UI_NATIVE_WINDOW_CLASS_NAME` "PowerToys Settings" |
| 13 | Document Setup dialog | 6 of 6 | view < `#32770` "Document Setup" |
| 14 | Tools panel | 6 of 6 | view < `OWL.Toolbar` < `OWL.ToolbarContainer` < `OWL.Dock` |
| 15 | Layers, Essentials Classic | 6 of 6 | as Layers |
| 16 | Canvas after a restart | 6 of 6 | as step 1 |
| 17 | Layers after a restart | 6 of 6 | as Layers |

- **Panels look alike.** Every native panel is an untitled `OWL.Palette`
  holding a view whose window text is the ANSI string "OS_ViewContainer"
  read as UTF-16, followed by changing bytes. Nothing in the chain names the
  panel: Layers, Swatches, Color and Properties give the same chain.
- **CEP windows.** Clicks reach the hook (the message goes to the
  `illustrator` window); wheel messages never do, though the panels scrolled.
  CEF runs their input on another thread. The GUID class above
  `CefBrowserWindow` for the Libraries panel was `a477fefc-...` before the
  restart and `da6f6c8a-...` after it.
- **Modal dialogs.** Their wheel and button messages pass through the hook
  too; the probe's idle-time writer only ran once the dialog closed, so the
  records came late but carry the right windows.
- **Menus.** A click in an open menu is under a `#32768` window.

## Answer

- **Canvas**: detected right in every arrangement (`OWL.Document` among the
  ancestors). Pass.
- **Layers panel**: cannot be told from other native panels by class, text
  or shape. Fail; its fallback is taken.
- **Libraries panel**: detectable only as "a CEP panel hosted in a panel
  frame", which also covers any other extension's panel. Its own window has
  no stable mark. Fail for the strict bar; the weaker signal still feeds
  Swatch Guard (S4).
- **Other kinds**: dialogs, menus, the Tools panel, CEP windows of their own
  and the application bar are each told apart by one ancestor class.
- **Wheel over CEP**: never passes Illustrator's event loop on Windows, so a
  wheel boost cannot act on CEP panels or windows.

The rules are in `core/platform/window-classes.json`.

## Design Changed

- Scroll Boost (`docs/scroll-boost.md`): `allExceptCanvas` stays the default. The
  `layersPanelOnly` scope is dropped from the initial commit (a TODO item
  keeps the data). CEP panels are out of reach of the boost, as expected;
  the Custom Layers Panel keeps its own `wheelMultiplier`.
- Swatch Guard (`docs/swatch-guard.md`): the library signal is a click in a `cepPanel`
  that is not one of ours. The deliberate signal cannot name the Swatches
  panel, Color Guide or Recolor Artwork, so it becomes "any other window"
  (S4 has the rule).
- The core's input service (P10) classifies by walking the ancestors
  against `window-classes.json`, first rule wins, unknown means `other`.

## Fallback

- Layers panel: the experimental scope stays hidden; `TODO.md` records why.
- Libraries panel: Swatch Guard combines the CEP-panel click with timing and
  the selection's paint (S4) rather than relying on the panel's identity,
  and its `action` defaults to `quarantine`; `remove` (D5) stays a choice.
