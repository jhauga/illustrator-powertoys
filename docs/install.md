# Install

Illustrator PowerToys installs into Illustrator 2026 on Windows by hand
from a zip. A Windows setup program and the macOS package and zip follow
in a later alpha, and their steps are here already.

<!-- getting-started:start -->

## Requirements

- Adobe Illustrator 2026 (version 30.x).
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
3. Follow `INSTALL.txt` inside it: two folders to copy, one into
   Illustrator's `Plug-ins` folder and one into
   `%APPDATA%\Adobe\CEP\extensions`.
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

To install from the zip instead, follow `INSTALL.txt` inside it. Alpha zips
are not notarized, and Illustrator does not load a plugin that macOS has
quarantined, so clear the quarantine flag on the unzipped folder first:

```bash
xattr -dr com.apple.quarantine ~/Downloads/illustrator-powertoys
```

## First Run

Open **Edit > Preferences > PowerToys Settings…** on Windows, or
**Illustrator > Settings > PowerToys Settings…** on macOS. The welcome page
lists every module with a switch, so modules that start switched off are easy
to find.

## Uninstall

- **Windows**: after a zip install, follow the Uninstall part of
  `INSTALL.txt`. After the setup program, Settings > Apps > Installed apps >
  Illustrator PowerToys > Uninstall; settings and logs are kept unless you
  choose to remove them when it asks.
- **macOS**: run `uninstall.sh` from the zip or from
  `/Library/Application Support/illustrator-powertoys/`.

<!-- getting-started:end -->
