# Roadmap sequence, as of 11-29-26

The order the work to `1.0.0` is best taken in, milestone by milestone.
`TODO.md` is the queue and holds every item; this file is the order the
sections are taken in and what has to be true to leave each milestone.
Rewritten when a milestone closes and when `## Current` is refilled.

## What just closed

M0, the initial commit, `1.0.0-alpha.0.0.0`: the core, the eight modules,
the build, the tests, the packaging, the documentation site and the
repository around them, worked in phases P0 to P20 on a local branch and
squashed into one `initial commit` on `main`. Every module is built and
passes its Windows checks: 153 Catch2 cases, 148 Node tests, the full
integration run on Illustrator 30.8.2, and 196 of the 204 manual rows (8
need a touchpad, a Mac or the owner's Creative Cloud library). Publishing
(P21) pushes `main`, switches the site on and makes the first release.

Two parts of M0's exit move on, each with its `TODO.md` item:

- **The Windows setup program** is written but not compiled: Inno Setup 6
  is not installed and testing it needs the owner at two UAC prompts (D18).
  The first release ships the Windows zip.
- **The macOS build** is written but not built or checked (D11); its
  packages come with M1's macOS sitting.

Moved from P1 and done 11-29-26: the load check in Illustrator 31.x, by
the owner's try with the release build (D12).

## The sequence

### M1: Alpha hardening, 1.0.0-alpha.0.x.y

Fixes and checks only, from `## Alpha Hardening`.

1. **Windows fixes from the sitting and the doc review**, in `## Current`
   now: Command Palette placeholder items and ranking, menu shortcut key
   boxes; then the setup program (once Inno Setup 6 is installed) and the
   intermittent `custom-layers-panel-edits` failure.
2. **The rest of the Windows items**: the input hook's first wheel event
   over a window, the Illustrator hang met in a script's file open, the Esc
   decision in PowerToys Settings, the accessibility pass, the Windows 10
   check.
3. **macOS** (D11), when a Mac is available: build, the macOS checks, the
   package and zip, the Command Palette's default shortcut there, and the
   macOS half of every manual checklist.
4. **The manual rows not yet run** (a touchpad, the owner's Creative Cloud
   library, D17), then a week of the owner's daily use.

Exit: macOS verified; every manual checklist passed on both systems; the
performance targets met; a week of the owner's daily use with no crash.

### M2: Alpha completion, 1.0.0-alpha.1.0.0 and on

The "Beyond the Initial Scope" items chosen for `1.0.0`.

Exit: those items done; Illustrator 31.x support decided (D12).

### M3: Beta, 1.0.0-beta.0.0.0

Signing, installers and the interfaces frozen.

Exit: a signed Windows installer; a signed and notarized macOS package;
uninstall and upgrade tested; the module interface and the bridge protocol
frozen at v1.

### M4: Release candidate, 1.0.0-rc.0.0.0

Exit: the compatibility matrix green; no open crash or data-loss bug; the
re-test of unofficial techniques green on the latest 30.x; the name review
done (D13).

### M5: Release, 1.0.0

Exit: `1.0.0` tagged and released; the site updated; `TODO.md`'s
`## Current` refilled for `1.1.0-alpha.0.0.0`.

## Decisions

The owner's decisions that `TODO.md` names by number. Open ones are marked.

| # | Decision | Choice |
| --- | --- | --- |
| D1 | License | MIT |
| D2 | Build system | CMake, modules found by glob |
| D3 | Git history before the initial commit | A local `wip` branch, squashed into one `initial commit` on `main` |
| D4 | Modules on by default | On: Color Copy, Command Palette, Custom Layers Panel. Off: the four that edit documents, write files or hook input |
| D5 | Swatch Guard's action | A choice; quarantine into a swatch group by default, since the Libraries panel cannot be told apart |
| D6 | Installers | Inno Setup on Windows, `pkgbuild` and `productbuild` on macOS |
| D7 | Publishing | A public repository, `jhauga/illustrator-powertoys`, pushed with no stop |
| D8 | Scroll Boost's key on macOS | Ctrl on both systems (Control on macOS) |
| D9 | Command Palette's default shortcut | Ctrl+Alt+Shift+Q, checked free in Illustrator's default set |
| D10 | Color Copy's CSS format | Custom properties, `--brand-blue: #1A2B3C;` |
| D11 | macOS verification | **Open in M1**: the initial commit ships Windows-verified and macOS unverified; a Mac is not known to be available, so M1 starts with the Windows items |
| D12 | Illustrator 2027 (31.x) | **Open in M2**: the target is 30.x. Tried 11-29-26: the 30.x build loads and works in 31.x and passes the suite check there, and the docs name 2027 as tried; the unofficial modules' re-test there decides support |
| D13 | The name | Kept, with a notice of no affiliation and original marks; **reviewed before `1.0.0`** |
| D14 | Paths a global gitignore excludes | The repository tracks its `.gitignore`, its workflows, the roadmap, the constants and the spike reports |
| D15 | The SDK | Built against the 2027 (31.0) SDK, which 30.8.2 loads with every suite |
| D16 | The test sitting | Driven through the desktop, the settings folders copied first and put back |
| D17 | Swatch Guard's library rows | **Open, LATER**: run with M1's checklists |
| D18 | The Windows setup program | **Open, LATER**: compiled and tested once Inno Setup 6 is installed, by M3 |

## What that leaves

M1, from `## Current`: four items, two of them ready to work on Windows
now, and two that wait on the owner (Inno Setup 6) or on more full runs.
