# Module Template

The folder a new module starts from. It builds into test builds only, and
shows each part a module can have.

| Path | Holds |
| --- | --- |
| `module.json` | The manifest: id, name, summary, default state, tested hosts, docs slug, and the settings schema with defaults |
| `native/TemplateModule.cpp` | The host side: `Register`, `Enable`, `Disable`, and the one-line registration |
| `native/logic/` | Rules that do not need the SDK, built into the unit-tested logic library |
| `tests/native/` | Catch2 tests for `native/logic/` |
| `tests/manual.md` | The manual checklist, with a Windows and a macOS column |

Optional parts, added only when a module needs them:

| Path | Holds |
| --- | --- |
| `ui/settings-page.js` | A custom settings page exporting `render(container, api)`, instead of the generated one |
| `ui/<panel>/` | A CEP panel or window, listed in `module.json` under `ui.extensions` |
| `data/` | Catalogs and rule tables the module reads |
| `tests/ui/` | `node --test` tests for the module's UI code |
| `tests/integration/` | ExtendScript scenarios run by `tools/integration/run.ps1` and `run.sh` |
| `module.cmake` | Extra libraries or frameworks to link |

## Starting a Module

1. Copy this folder to `modules/<new-id>/`. The id is kebab-case and
   permanent, since it is the module's settings key.
2. In `module.json`, set the id, name, summary, `defaultEnabled`,
   `testedHosts`, `docs` and the settings.
3. Rename `TemplateModule` and `TemplateLogic`, and change the id in
   `IPT_REGISTER_MODULE` to match `module.json`.
4. Copy the three pages in `docs/_templates/` to `docs/<slug>.md`,
   `docs/<slug>_quickstart.md` and `docs/<slug>_cheatsheet.md`.
5. Rewrite `tests/manual.md` for the new module.

The full guide is `docs/module-authoring.md`.
