# Versioning

Every release has one version, kept in the `VERSION` file at the root of
the repository. Everything else that shows a version, from the About page
to the installer, reads it from there.

## The Format

```text
<target>-<stage>.<A>.<B>.<C>        for example 1.2.0-beta.0.3.1
```

| Part | Meaning |
| --- | --- |
| Target | The release this work is heading for, such as `1.0.0`. It changes only when the target does |
| Stage | `alpha`, then `beta`, then `rc` (release candidate), then none: the release itself |
| A.B.C | Progress within the stage, counted as below |

A release has no stage: `1.0.0`, then `1.0.1` or `1.1.0`, as in
[Semantic Versioning](https://semver.org/). The format is valid semantic
versioning, so versions sort as expected: within a stage by A, then B, then
C, and `alpha` before `beta` before `rc` before the release.

```text
1.0.0-alpha.1.4.2  <  1.0.0-alpha.2.0.0  <  1.0.0-beta.0.0.0  <  1.0.0-rc.0.0.0  <  1.0.0
```

## What Each Bump Means

| Bump | When | Example |
| --- | --- | --- |
| C | Fixes, speed, documentation, tests: nothing a person using it would notice as new | `alpha.0.0.0` to `alpha.0.0.1` |
| B | Something new that keeps working with what came before: a module, a setting, a command. C starts again at 0 | `alpha.0.0.3` to `alpha.0.1.0` |
| A | A breaking change: modules must be changed to build, the settings file is changed in a way that cannot be undone, or the protocol between the windows and the plug-in changes. B and C start again at 0 | `alpha.0.4.2` to `alpha.1.0.0` |
| Stage | A milestone is met: beta, then release candidate. A.B.C start again at 0 | `alpha.2.3.1` to `beta.0.0.0` |
| Release | The release candidate is ready: the stage is dropped | `rc.0.1.0` to `1.0.0` |
| Target | Work starts on the next release: compatible work on `1.1.0`, breaking work on `2.0.0` | `1.0.0` to `1.1.0-alpha.0.0.0` |

Each release gets one bump, for the largest change in it, and a tag
`v<version>` with a GitHub Release, marked as a pre-release while the
version has a stage.

## Where the Version Shows

| Where | How it gets there |
| --- | --- |
| PowerToys Settings > About, and the log | Built into the plug-in from `VERSION` |
| The CEP extension's manifest | Written from `VERSION` when the extension is packaged |
| The Windows installer and the plug-in's file properties | Written from `VERSION` |
| The macOS package | Written from `VERSION` |
| `CHANGELOG.md` | One heading per release, the newest matching `VERSION` |

Windows file properties, macOS bundles and CEP manifests take numbers only,
so they carry the target (`1.0.0`, or `1.0.0.0` where four numbers are
needed) for every pre-release of it. The full version is the one the
About page and the log show.

## Bumping

Changes since the last release are recorded under a `## [Unreleased]`
heading above the newest version, added when the first of them is.
`tools/version.mjs` reads, checks and bumps the version, and a bump turns
that heading into the new version's, so a released changelog opens with
its newest version:

```bash
node tools/version.mjs get          # the version
node tools/version.mjs check        # is VERSION valid
node tools/version.mjs bump c       # or b, a
node tools/version.mjs bump stage beta
node tools/version.mjs bump release
node tools/version.mjs bump target 1.1.0
node tools/version.mjs notes        # this version's CHANGELOG.md section
```

`node tools/check-drift.mjs` then checks that the version is written out
nowhere else.
