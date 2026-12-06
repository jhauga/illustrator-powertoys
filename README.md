# Illustrator PowerToys

`Ctrl + click` to view [illustrator-powertoys documentation](https://jhauga.github.io/illustrator-powertoys/index.html)

A resident utility for Adobe Illustrator made of small, independent modules
that each fix one everyday inconvenience and can each be switched on and off.
Not affiliated with, endorsed by, or sponsored by Adobe or Microsoft.

## Getting Started

### Requirements

- Adobe Illustrator 2026 (version 30.x), or Illustrator 2027 (version 31.x).
  2026 is the version every check runs on; 2027 has been tried and works.
  There, Scroll Boost and Swatch Guard ask for your OK on their pages
  before they start, until they have been re-tested on it.
- Windows 10 or 11, x64. The code is written for macOS on Apple silicon or
  Intel too, but not yet built or tested there; the macOS packages come
  once it has been tested on a Mac.

### Download

Download the file for your system from the
[latest release](https://github.com/jhauga/illustrator-powertoys/releases/latest):

| System | File |
| --- | --- |
| Windows | `illustrator-powertoys-<version>-windows-x64.zip` |

A Windows setup program and the macOS package and zip follow in a later
alpha; their steps are below.

### Install on Windows

1. Quit Illustrator.
2. Right-click the zip, choose **Properties**, tick **Unblock** if it is
   there, and choose **OK**. Then extract the whole zip.
3. Double-click `install.cmd` in the extracted folder. It installs into
   every Illustrator 2026 and 2027 it finds; choose **Yes** when Windows
   asks for administrator permission for the `Plug-ins` folder. For one
   version only, run `install.cmd -Version 2027` from a Command Prompt
   there. `INSTALL.txt` has the steps to copy the two folders by hand
   instead.
4. Start Illustrator.

With the setup program instead, run
`illustrator-powertoys-<version>-windows-x64-setup.exe` and choose the
Illustrator versions to install into. Alpha builds are not code signed, so
Windows SmartScreen may show "Windows protected your PC": choose
**More info**, then **Run anyway**.

### Install on macOS

1. Quit Illustrator.
2. Open `illustrator-powertoys-<version>-macos-universal.pkg` and follow the
   installer.
3. Start Illustrator.

To install from the zip instead, unzip it and run its `install.sh` in
Terminal. Alpha zips are not notarized, and Illustrator does not load a
plugin that macOS has quarantined, so the script clears the quarantine flag
on the unzipped folder first; it asks for an administrator's password for
the `Plug-ins` folder, and takes `--version 2027` for one version only:

```bash
bash ~/Downloads/illustrator-powertoys/install.sh
```

### First Run

Open **Edit > Preferences > PowerToys Settings…** on Windows, or
**Illustrator > Settings > PowerToys Settings…** on macOS. The welcome page
lists every module with a switch, so modules that start switched off are easy
to find.

### Uninstall

- **Windows**: after a zip install, double-click `uninstall.cmd` from the
  zip; it asks whether to remove your settings and logs too. After the
  setup program, Settings > Apps > Installed apps >
  Illustrator PowerToys > Uninstall; settings and logs are kept unless you
  choose to remove them when it asks.
- **macOS**: run `uninstall.sh` from the zip or from
  `/Library/Application Support/illustrator-powertoys/`.

## Modules

<!-- modules:start -->

| Module | What it does | Starts | Docs |
| --- | --- | --- | --- |
| PowerToys Settings | The module system and its settings window, opened from Illustrator's Preferences menu. | Always | [Guide](docs/powertoys-settings.md), [quickstart](docs/powertoys-settings_quickstart.md), [cheatsheet](docs/powertoys-settings_cheatsheet.md) |
| Color Copy | Copies the fill or stroke color of the selection as HEX, RGB, CMYK, HSL or a CSS custom property. | On | [Guide](docs/color-copy.md), [quickstart](docs/color-copy_quickstart.md), [cheatsheet](docs/color-copy_cheatsheet.md) |
| Command Palette | A search box that finds and runs any Illustrator menu command by name, with the ones you used last first. | On | [Guide](docs/command-palette.md), [quickstart](docs/command-palette_quickstart.md), [cheatsheet](docs/command-palette_cheatsheet.md) |
| Custom Layers Panel | A Layers panel you can tune: row height, room after the last layer, an end rule, and smooth scrolling through large documents. Its menu has Power Rename, and switches for Alt-drag copies, groups and Pathfinder results. | On | [Guide](docs/custom-layers-panel.md), [quickstart](docs/custom-layers-panel_quickstart.md), [cheatsheet](docs/custom-layers-panel_cheatsheet.md) |
| Layers Bottom Cue | Makes the bottom of the Layers panel obvious: an end marker layer under the last layer, or a highlight color on it. | Off | [Guide](docs/layers-bottom-cue.md), [quickstart](docs/layers-bottom-cue_quickstart.md), [cheatsheet](docs/layers-bottom-cue_cheatsheet.md) |
| Scroll Boost | Faster mouse wheel and trackpad scrolling inside Illustrator only, without touching system mouse settings. | Off | [Guide](docs/scroll-boost.md), [quickstart](docs/scroll-boost_quickstart.md), [cheatsheet](docs/scroll-boost_cheatsheet.md) |
| Snapshot Saver | Saves timestamped backup copies of changed documents to a folder, without touching the documents themselves. | Off | [Guide](docs/snapshot-saver.md), [quickstart](docs/snapshot-saver_quickstart.md), [cheatsheet](docs/snapshot-saver_cheatsheet.md) |
| Swatch Guard | Keeps gradients, patterns and colors applied from CC Libraries or swatch libraries from piling up in the Swatches panel, and never touches swatches you made on purpose. | Off | [Guide](docs/swatch-guard.md), [quickstart](docs/swatch-guard_quickstart.md), [cheatsheet](docs/swatch-guard_cheatsheet.md) |

<!-- modules:end -->

## Settings

Settings are stored per user as JSON and edited from the settings window,
where changes apply as they are made and a refused value shows the reason
under its field. The file is written at the first start, whole, with every
default, so it is easy to read; a file that cannot be read is set aside as
`settings.json.bad-<date>` and the defaults are used. The window is described
in [docs/powertoys-settings.md](docs/powertoys-settings.md).

| | Windows | macOS |
| --- | --- | --- |
| Settings | `%APPDATA%\illustrator-powertoys\settings.json` | `~/Library/Application Support/illustrator-powertoys/settings.json` |
| Logs | `%LOCALAPPDATA%\illustrator-powertoys\logs\` | `~/Library/Logs/illustrator-powertoys/` |

**Safe mode** starts Illustrator with every module switched off. It turns on
by itself after a start that crashed, or by hand with a file named
`safe-mode` in the settings folder or the environment variable
`IPT_SAFE_MODE=1`.

## Documentation

The full documentation is in [docs/](docs/README.md), also published as the
[documentation site](https://jhauga.github.io/illustrator-powertoys/), with
each module's guide, quickstart and cheatsheet.

- `node tools/gen-docs.mjs` keeps the site's copies, the module tables and
  the menu in step; `--check` says what is out of date.
- `node tools/check-site.mjs --local` checks every link in the docs.
- [DESIGN_LANGUAGE.md](DESIGN_LANGUAGE.md) holds the mark, colors, contrast
  ratios and type the site and the icons follow.

## Building From Source

### Prerequisites

- The Adobe Illustrator SDK, 2026 or later, from the Adobe Developer
  Console, unpacked, with the environment variable `AI_SDK_ROOT` pointing at
  it. The SDK is licensed by Adobe and is never committed to this
  repository.
- CMake 3.28 or newer, Python 3.10 or newer, and Node 20 or newer.
- Windows: Visual Studio 2026 with **Desktop development with C++**. Its own
  CMake works, from a Developer PowerShell for Visual Studio.
- macOS: Xcode 15.2 or later and its Command Line Tools.

### Windows

```powershell
$env:AI_SDK_ROOT = "C:\SDKs\Illustrator SDK"
cmake --preset win-x64
cmake --build --preset win-x64-release
.\tools\dev-install.ps1
```

`dev-install.ps1` copies the build into
`<Illustrator>\Plug-ins\illustrator-powertoys\`, writes the CEP manifest
into `ui\CSXS\`, links `ui\` into
`%APPDATA%\Adobe\CEP\extensions\com.illustratorpowertoys`, and sets CSXS 12
`PlayerDebugMode`, so CEP loads the unsigned development copy of the
windows. It refuses to run while Illustrator is open, and needs either an
elevated prompt or write access to the plug-in folder; `-Uninstall` removes
the plug-in and the link again.

### macOS

```bash
export AI_SDK_ROOT="$HOME/SDKs/Illustrator SDK"
cmake --preset mac-universal
cmake --build --preset mac-universal-release
sudo tools/dev-install.sh
```

### Tests

```bash
cmake --preset logic-only
cmake --build --preset logic-only
ctest --preset logic-only
node --test "tests/ui/*.test.mjs" "tests/tools/*.test.mjs"
```

The `logic-only` preset builds and tests everything that does not need the
SDK.

The integration tests run in Illustrator itself, with a build that carries
the test hooks and the template module installed. Each runner starts its own
copy of Illustrator, runs every scenario in `tools/integration/scenarios/`
and `modules/*/tests/integration/`, writes `build/integration-results.json`,
and quits. It will not start while Illustrator is already open.

```powershell
cmake --preset win-x64-test
cmake --build --preset win-x64-test-release
.\tools\dev-install.ps1 -Preset win-x64-test
.\tools\integration\run.ps1
```

On macOS, the same with the `mac-universal-test` presets and
`tools/integration/run.sh`, which drives Illustrator through AppleScript.

With `PlayerDebugMode` on, an open settings window has a remote debugging
port, 8701 (`ui/.debug`). `tools/integration/cdp.mjs` evaluates code in the
window and takes screenshots there:

```powershell
node tools/integration/cdp.mjs --port 8701 --eval "document.title"
node tools/integration/cdp.mjs --port 8701 --screenshot build/settings.png
```

A third build, `win-x64-spikes` (`mac-universal-spikes` on macOS), adds the
spike probes: experiments under Window › PowerToys › Spikes that answer
design questions before modules rely on them. It never ships.
[modules/spike-probes/README.md](modules/spike-probes/README.md) describes
the probes and the scripts that drive them.

```powershell
cmake --preset win-x64-spikes
cmake --build --preset win-x64-spikes-release
.\tools\dev-install.ps1 -Preset win-x64-spikes -Spikes
```

### Packaging

```powershell
cmake --build --preset win-x64-release
node tools/package.mjs
```

`tools/package.mjs` packages the release build for the system it runs on
into `dist/`: the zip, with the plug-in, the CEP extension, `INSTALL.txt`
and the license, and, where its tool is installed, the installer
(`installer/windows/illustrator-powertoys.iss` with Inno Setup 6 on
Windows, `installer/macos/build-pkg.sh` on a Mac). The CEP extension is
signed with ZXPSignCmd from Adobe's CEP resources, on `PATH` or named by
`IPT_ZXPSIGNCMD`: with the certificate in `IPT_ZXP_CERT` and its password in
`IPT_ZXP_PASSWORD`, or else a self-signed one made for the run and deleted
after it. `--unsigned` skips signing, for a CEP in debug mode only.

`node tools/check-drift.mjs` checks the repository's own rules: the version
written out nowhere but `VERSION` and the newest `CHANGELOG.md` heading, no
en or em dashes, and a CEP manifest that can be made.

## Adding a Module

1. Copy `modules/_template/` to `modules/<new-id>/`. The id is kebab-case and
   permanent, since it is the module's settings key.
2. Edit `module.json`: id, name, summary, default state, tested hosts, docs
   slug, and the settings with their defaults.
3. Rename the class in `native/TemplateModule.cpp` and register it with
   `IPT_REGISTER_MODULE(NewModule, "<new-id>")`.
4. Implement `Register`, `Enable` and `Disable`. Rules that do not need the
   SDK go in `native/logic/`, with tests in `tests/native/`.
5. Copy the three pages in `docs/_templates/` to `docs/<slug>.md`,
   `docs/<slug>_quickstart.md` and `docs/<slug>_cheatsheet.md`, then run
   `node tools/gen-docs.mjs`.
6. Configure and build. The new folder is picked up on its own.

The settings page, the CEP manifest, the module tables and the site's menu
are all generated from `module.json`, so nothing outside the module's folder
and its three docs pages is edited by hand. The full guide is
[docs/module-authoring.md](docs/module-authoring.md).

## Versioning

Versions take the form `<target>-<stage>.<A>.<B>.<C>`, for example
`1.0.0-beta.0.2.1`: the release the work is heading for, the stage (`alpha`,
`beta`, `rc`), and progress within the stage. `C` moves for fixes, `B` for
compatible additions, and `A` for breaking changes. Every form is valid
semver. The single source is the `VERSION` file; see
[docs/versioning.md](docs/versioning.md).

## Known Limits

- Illustrator's own panels, such as Layers and Swatches, cannot be restyled.
  The Custom Layers Panel is a separate panel instead.
- Illustrator's Preferences dialog cannot take new pages, so **PowerToys
  Settings…** opens a window of its own.
- Swatch additions cannot be blocked, only cleaned up right after they
  happen.
- Scroll speed is not part of Illustrator's plugin API. Scroll Boost relies on
  in-process event handling that is re-tested after every Illustrator update.

## Contributing

Issues and pull requests are welcome. Each module lives in its own folder and
keeps to the rules in [docs/module-authoring.md](docs/module-authoring.md).

## License

[MIT](LICENSE).

## Trademarks

Adobe and Illustrator are trademarks or registered trademarks of Adobe in the
United States and other countries. PowerToys is a trademark of Microsoft
Corporation. This project is independent and is not affiliated with,
endorsed by, or sponsored by Adobe or Microsoft.
