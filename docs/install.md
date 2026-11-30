# Install

Illustrator PowerToys installs into Illustrator 2026 and 2027 on Windows
from a zip, with a script inside it that copies its two folders. A Windows
setup program and the macOS package and zip follow in a later alpha, and
their steps are here already.

<!-- getting-started:start -->

## Requirements

- Adobe Illustrator 2026 (version 30.x), or Illustrator 2027 (version 31.x).
  2026 is the version every check runs on; 2027 has been tried and works.
  There, Scroll Boost and Swatch Guard ask for your OK on their pages
  before they start, until they have been re-tested on it.
- Windows 10 or 11, x64. The code is written for macOS on Apple silicon or
  Intel too, but not yet built or tested there; the macOS packages come
  once it has been tested on a Mac.

## Download

Download the file for your system from the
[latest release](https://github.com/jhauga/illustrator-powertoys/releases/latest):

| System | File |
| --- | --- |
| Windows | `illustrator-powertoys-<version>-windows-x64.zip` |

A Windows setup program and the macOS package and zip follow in a later
alpha; their steps are below.

## Install on Windows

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

## Install on macOS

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

## First Run

Open **Edit > Preferences > PowerToys Settings…** on Windows, or
**Illustrator > Settings > PowerToys Settings…** on macOS. The welcome page
lists every module with a switch, so modules that start switched off are easy
to find.

## Uninstall

- **Windows**: after a zip install, double-click `uninstall.cmd` from the
  zip; it asks whether to remove your settings and logs too. After the
  setup program, Settings > Apps > Installed apps >
  Illustrator PowerToys > Uninstall; settings and logs are kept unless you
  choose to remove them when it asks.
- **macOS**: run `uninstall.sh` from the zip or from
  `/Library/Application Support/illustrator-powertoys/`.

<!-- getting-started:end -->
