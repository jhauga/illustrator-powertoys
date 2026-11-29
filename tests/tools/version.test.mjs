import { test, describe } from 'node:test';
import assert from 'node:assert/strict';
import { mkdtempSync, writeFileSync, readFileSync, rmSync, existsSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

import {
  VERSION_PATTERN,
  parseVersion,
  formatVersion,
  compareVersions,
  bumpVersion,
  deriveFields,
  rollChangelog,
  readVersionFile,
  changelogSection,
  newestChangelogVersion,
  main,
  VersionError,
} from '../../tools/version.mjs';

describe('format', () => {
  test('accepts releases and every stage', () => {
    for (const v of ['0.0.0', '1.0.0', '12.3.40', '1.0.0-alpha.0.0.0', '1.0.0-beta.2.10.3',
      '2.0.0-rc.0.0.1']) {
      assert.ok(VERSION_PATTERN.test(v), v);
      assert.equal(formatVersion(parseVersion(v)), v);
    }
  });

  test('refuses anything else', () => {
    for (const v of ['1.0', '1.0.0.0', '01.0.0', '1.0.0-alpha', '1.0.0-alpha.0.0',
      '1.0.0-alpha.0.0.0.0', '1.0.0-dev.0.0.0', '1.0.0-alpha.01.0.0', 'v1.0.0', ' 1.0.0',
      '1.0.0-Alpha.0.0.0', '1.0.0+build.1']) {
      assert.ok(!VERSION_PATTERN.test(v), v);
      assert.throws(() => parseVersion(v), VersionError, v);
    }
  });
});

describe('precedence', () => {
  test('follows semver across stages and progress numbers', () => {
    const ordered = [
      '1.0.0-alpha.0.0.0',
      '1.0.0-alpha.0.0.1',
      '1.0.0-alpha.0.1.0',
      '1.0.0-alpha.0.10.0',
      '1.0.0-alpha.1.0.0',
      '1.0.0-beta.0.0.0',
      '1.0.0-rc.0.0.0',
      '1.0.0-rc.0.1.0',
      '1.0.0',
      '1.0.1',
      '1.1.0-alpha.0.0.0',
      '1.1.0',
      '2.0.0-alpha.0.0.0',
    ];
    for (let i = 0; i < ordered.length - 1; i++) {
      assert.ok(compareVersions(ordered[i], ordered[i + 1]) < 0, `${ordered[i]} < ${ordered[i + 1]}`);
      assert.ok(compareVersions(ordered[i + 1], ordered[i]) > 0, `${ordered[i + 1]} > ${ordered[i]}`);
    }
    assert.equal(compareVersions('1.0.0-beta.1.2.3', '1.0.0-beta.1.2.3'), 0);
  });
});

describe('bump rules', () => {
  test('C, B and A within a stage, with resets', () => {
    assert.equal(bumpVersion('1.0.0-alpha.0.0.0', 'c'), '1.0.0-alpha.0.0.1');
    assert.equal(bumpVersion('1.0.0-alpha.0.0.3', 'b'), '1.0.0-alpha.0.1.0');
    assert.equal(bumpVersion('1.0.0-alpha.0.4.2', 'a'), '1.0.0-alpha.1.0.0');
  });

  test('C, B and A on a release move patch, minor and major', () => {
    assert.equal(bumpVersion('1.0.0', 'c'), '1.0.1');
    assert.equal(bumpVersion('1.0.3', 'b'), '1.1.0');
    assert.equal(bumpVersion('1.4.2', 'a'), '2.0.0');
  });

  test('a stage moves forward and resets the progress numbers', () => {
    assert.equal(bumpVersion('1.0.0-alpha.2.3.1', 'stage', 'beta'), '1.0.0-beta.0.0.0');
    assert.equal(bumpVersion('1.0.0-beta.0.5.0', 'stage', 'rc'), '1.0.0-rc.0.0.0');
    assert.equal(bumpVersion('1.0.0-alpha.0.0.0', 'stage', 'rc'), '1.0.0-rc.0.0.0');
  });

  test('a stage never moves back, sideways, or from a release', () => {
    assert.throws(() => bumpVersion('1.0.0-beta.0.0.0', 'stage', 'beta'), VersionError);
    assert.throws(() => bumpVersion('1.0.0-rc.0.0.0', 'stage', 'beta'), VersionError);
    assert.throws(() => bumpVersion('1.0.0-beta.0.0.0', 'stage', 'alpha'), VersionError);
    assert.throws(() => bumpVersion('1.0.0-alpha.0.0.0', 'stage', 'gamma'), VersionError);
    assert.throws(() => bumpVersion('1.0.0', 'stage', 'beta'), VersionError);
  });

  test('release drops the suffix of an rc only', () => {
    assert.equal(bumpVersion('1.0.0-rc.0.1.0', 'release'), '1.0.0');
    assert.throws(() => bumpVersion('1.0.0-beta.0.1.0', 'release'), VersionError);
    assert.throws(() => bumpVersion('1.0.0', 'release'), VersionError);
  });

  test('target starts the next target at alpha.0.0.0', () => {
    assert.equal(bumpVersion('1.0.0', 'target', '1.1.0'), '1.1.0-alpha.0.0.0');
    assert.equal(bumpVersion('1.0.0', 'target', '2.0.0'), '2.0.0-alpha.0.0.0');
    assert.equal(bumpVersion('1.0.0-beta.0.2.0', 'target', '2.0.0'), '2.0.0-alpha.0.0.0');
  });

  test('target must be a plain version above the current target', () => {
    assert.throws(() => bumpVersion('1.0.0', 'target', '1.0.0'), VersionError);
    assert.throws(() => bumpVersion('1.0.0', 'target', '0.9.0'), VersionError);
    assert.throws(() => bumpVersion('1.0.0-alpha.0.0.0', 'target', '1.0.0'), VersionError);
    assert.throws(() => bumpVersion('1.0.0', 'target', '1.1.0-alpha.0.0.0'), VersionError);
    assert.throws(() => bumpVersion('1.0.0', 'target'), VersionError);
  });

  test('unknown bumps are refused', () => {
    assert.throws(() => bumpVersion('1.0.0', 'd'), VersionError);
  });
});

describe('derived fields', () => {
  test('numeric fields carry the target for every pre-release', () => {
    const d = deriveFields('1.0.0-alpha.0.1.0');
    assert.equal(d.full, '1.0.0-alpha.0.1.0');
    assert.equal(d.numeric3, '1.0.0');
    assert.equal(d.numeric4, '1.0.0.0');
    assert.equal(d.stage, 'alpha');
    assert.equal(d.progress, '0.1.0');
    assert.equal(d.prerelease, true);
    assert.equal(deriveFields('1.0.0-beta.3.0.0').numeric4, '1.0.0.0');
  });

  test('a release has no stage', () => {
    const d = deriveFields('1.2.3');
    assert.equal(d.numeric4, '1.2.3.0');
    assert.equal(d.stage, null);
    assert.equal(d.progress, null);
    assert.equal(d.prerelease, false);
  });
});

const CHANGELOG = `# Changelog

> Release mode: released.

## [Unreleased]

### Fixed

- Scroll Boost: the multiplier applies to horizontal scrolling.

## [1.0.0-alpha.0.0.0] - 2026-11-28

### Added

- Core: module system.

[Unreleased]: https://github.com/example/illustrator-powertoys/compare/v1.0.0-alpha.0.0.0...HEAD
[1.0.0-alpha.0.0.0]: https://github.com/example/illustrator-powertoys/releases/tag/v1.0.0-alpha.0.0.0
`;

describe('changelog', () => {
  test('moves the unreleased notes under a dated heading and updates the links', () => {
    const out = rollChangelog(CHANGELOG, '1.0.0-alpha.0.0.0', '1.0.0-alpha.0.0.1', '2026-12-01');
    assert.equal(out, `# Changelog

> Release mode: released.

## [Unreleased]

## [1.0.0-alpha.0.0.1] - 2026-12-01

### Fixed

- Scroll Boost: the multiplier applies to horizontal scrolling.

## [1.0.0-alpha.0.0.0] - 2026-11-28

### Added

- Core: module system.

[Unreleased]: https://github.com/example/illustrator-powertoys/compare/v1.0.0-alpha.0.0.1...HEAD
[1.0.0-alpha.0.0.1]: https://github.com/example/illustrator-powertoys/compare/v1.0.0-alpha.0.0.0...v1.0.0-alpha.0.0.1
[1.0.0-alpha.0.0.0]: https://github.com/example/illustrator-powertoys/releases/tag/v1.0.0-alpha.0.0.0
`);
  });

  test('keeps CRLF line endings', () => {
    const out = rollChangelog(CHANGELOG.replace(/\n/g, '\r\n'), '1.0.0-alpha.0.0.0',
      '1.0.0-alpha.0.0.1', '2026-12-01');
    assert.ok(out.includes('## [1.0.0-alpha.0.0.1] - 2026-12-01\r\n'));
    assert.ok(!/[^\r]\n/.test(out));
  });

  test('refuses an empty unreleased section unless allowed', () => {
    const empty = CHANGELOG.replace(/### Fixed\n\n- Scroll Boost[^\n]*\n\n/, '');
    assert.throws(() => rollChangelog(empty, '1.0.0-alpha.0.0.0', '1.0.0-alpha.0.0.1', '2026-12-01'),
      VersionError);
    const out = rollChangelog(empty, '1.0.0-alpha.0.0.0', '1.0.0-alpha.0.0.1', '2026-12-01',
      { allowEmpty: true });
    assert.ok(out.includes('## [Unreleased]\n\n## [1.0.0-alpha.0.0.1] - 2026-12-01\n\n## [1.0.0-alpha.0.0.0]'));
  });

  test('refuses a file with no unreleased heading', () => {
    assert.throws(() => rollChangelog('# Changelog\n', '1.0.0', '1.0.1', '2026-12-01'), VersionError);
  });
});

describe('command line', () => {
  function sandbox(version, changelog = CHANGELOG) {
    const dir = mkdtempSync(join(tmpdir(), 'ipt-version-'));
    if (version !== null) writeFileSync(join(dir, 'VERSION'), version);
    writeFileSync(join(dir, 'CHANGELOG.md'), changelog);
    return dir;
  }

  function run(args) {
    const out = [];
    const err = [];
    const code = main(args, { out: (s) => out.push(s), err: (s) => err.push(s) });
    return { code, out: out.join('\n'), err: err.join('\n') };
  }

  test('check passes on the repository VERSION', () => {
    assert.equal(run(['check']).code, 0);
  });

  test('get and check read the file', () => {
    const dir = sandbox('1.0.0-alpha.0.0.0\n');
    try {
      assert.equal(run(['get', '--root', dir]).out, '1.0.0-alpha.0.0.0');
      assert.equal(run(['check', '--root', dir]).code, 0);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test('check fails on a bad, padded, two-line or missing file', () => {
    for (const content of ['1.0\n', ' 1.0.0\n', '1.0.0\n1.0.1\n', '﻿1.0.0\n', null]) {
      const dir = sandbox(content);
      try {
        const r = run(['check', '--root', dir]);
        assert.equal(r.code, 1, JSON.stringify(content));
        assert.match(r.err, /^version: /);
      } finally {
        rmSync(dir, { recursive: true, force: true });
      }
    }
  });

  test('derive prints the fields as JSON', () => {
    const dir = sandbox('1.0.0-alpha.0.0.0\n');
    try {
      const fields = JSON.parse(run(['derive', '--root', dir]).out);
      assert.equal(fields.numeric4, '1.0.0.0');
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test('bump rewrites VERSION and CHANGELOG.md', () => {
    const dir = sandbox('1.0.0-alpha.0.0.0\n');
    try {
      const r = run(['bump', 'b', '--root', dir, '--date', '2026-12-02']);
      assert.equal(r.code, 0, r.err);
      assert.equal(readFileSync(join(dir, 'VERSION'), 'utf8'), '1.0.0-alpha.0.1.0\n');
      assert.equal(readVersionFile(dir), '1.0.0-alpha.0.1.0');
      const changelog = readFileSync(join(dir, 'CHANGELOG.md'), 'utf8');
      assert.ok(changelog.includes('## [1.0.0-alpha.0.1.0] - 2026-12-02'));
      assert.ok(!existsSync(join(dir, 'VERSION.tmp')));
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test('a dry run writes nothing', () => {
    const dir = sandbox('1.0.0-alpha.0.0.0\n');
    try {
      const r = run(['bump', 'c', '--root', dir, '--dry-run']);
      assert.equal(r.code, 0, r.err);
      assert.match(r.out, /1\.0\.0-alpha\.0\.0\.1/);
      assert.equal(readFileSync(join(dir, 'VERSION'), 'utf8'), '1.0.0-alpha.0.0.0\n');
      assert.equal(readFileSync(join(dir, 'CHANGELOG.md'), 'utf8'), CHANGELOG);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test('a refused bump writes nothing and exits 1', () => {
    const dir = sandbox('1.0.0-beta.0.0.0\n');
    try {
      const r = run(['bump', 'release', '--root', dir]);
      assert.equal(r.code, 1);
      assert.equal(readFileSync(join(dir, 'VERSION'), 'utf8'), '1.0.0-beta.0.0.0\n');
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test('unknown commands and options are refused', () => {
    assert.equal(run(['frobnicate']).code, 1);
    assert.equal(run(['get', '--bogus']).code, 2);
    assert.equal(run([]).code, 2);
    assert.equal(run(['--help']).code, 0);
  });
});

describe('release notes', () => {
  const text = [
    '# Changelog', '', '## [Unreleased]', '', '- Not yet.', '',
    '## [1.2.0-beta.0.1.0] - 2026-03-04', '', '### Added', '', '- A module.', '',
    '## [1.1.0] - 2026-01-02', '', '- Earlier.', '',
    '[Unreleased]: https://example.com/compare/v1.2.0-beta.0.1.0...HEAD', '',
  ].join('\n');

  test("a version's section, without its heading or the next one", () => {
    assert.equal(changelogSection(text, '1.2.0-beta.0.1.0'), '### Added\n\n- A module.');
    assert.equal(changelogSection(text, '1.1.0'), '- Earlier.');
    assert.equal(changelogSection(text, '1.2.0'), null);
  });

  test('the newest version heading skips Unreleased', () => {
    assert.equal(newestChangelogVersion(text), '1.2.0-beta.0.1.0');
    assert.equal(newestChangelogVersion('# Changelog\n\n## [Unreleased]\n'), null);
  });

  test('notes prints them, and refuses a version with none', () => {
    const dir = mkdtempSync(join(tmpdir(), 'ipt-notes-'));
    try {
      writeFileSync(join(dir, 'VERSION'), '1.2.0-beta.0.1.0\n');
      writeFileSync(join(dir, 'CHANGELOG.md'), text);
      const out = [];
      const err = [];
      const io = { out: (x) => out.push(x), err: (x) => err.push(x) };
      assert.equal(main(['notes', '--root', dir], io), 0);
      assert.equal(out.join('\n'), '### Added\n\n- A module.');
      assert.equal(main(['notes', '1.0.0', '--root', dir], io), 1);
      assert.match(err.join('\n'), /no "## \[1\.0\.0\]" heading/);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
});
