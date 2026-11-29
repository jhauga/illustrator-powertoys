import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { changelogProblem, findDashes, findVersionLiterals, isText, main, versionExempt } from '../../tools/check-drift.mjs';

const VERSION = '1.2.0-beta.0.1.0';

describe('version literals', () => {
  test('found outside VERSION and the changelog, by file and line', () => {
    const found = findVersionLiterals([
      { path: 'README.md', text: `# Title\n\nVersion ${VERSION} is out.\n` },
      { path: 'docs/install.md', text: 'Download the latest release.\n' },
      { path: 'VERSION', text: `${VERSION}\n` },
      { path: 'CHANGELOG.md', text: `## [${VERSION}] - 2026-03-04\n` },
    ], VERSION);
    assert.deepEqual(found, [{ path: 'README.md', line: 3 }]);
  });

  test('planning files and tests are data and history, not drift', () => {
    for (const path of ['TODO.md', 'TODO-archive.md', '.claude/current.roadmap.md', 'tests/manual/README.md',
      'tests/native/VersionTests.cpp', 'modules/color-copy/tests/manual.md', 'ui/x.test.mjs']) {
      assert.equal(versionExempt(path), true, path);
    }
    for (const path of ['README.md', 'docs/versioning.md', 'tools/version.mjs', 'cmake/Version.cmake']) {
      assert.equal(versionExempt(path), false, path);
    }
  });
});

describe('dashes', () => {
  test('en and em dashes are found, hyphens are not', () => {
    const found = findDashes([
      { path: 'a.md', text: 'one - two\nthree \u2013 four\n' },
      { path: 'b.js', text: '// five \u2014 six\n' },
    ]);
    assert.deepEqual(found, [
      { path: 'a.md', line: 2, char: 'en dash' },
      { path: 'b.js', line: 1, char: 'em dash' },
    ]);
  });

  test('binary files are skipped by name or by a NUL byte', () => {
    assert.equal(isText('logo.png', Buffer.from('text')), false);
    assert.equal(isText('notes.txt', Buffer.from([0x61, 0x00, 0x62])), false);
    assert.equal(isText('notes.txt', Buffer.from('plain')), true);
  });
});

describe('the changelog', () => {
  test('its newest heading must be VERSION', () => {
    const text = `# Changelog\n\n## [Unreleased]\n\n## [${VERSION}] - 2026-03-04\n\n- A module.\n`;
    assert.equal(changelogProblem(text, VERSION), null);
    assert.match(changelogProblem(text, '1.3.0'), /newest heading is 1\.2\.0-beta\.0\.1\.0, but VERSION is 1\.3\.0/);
    assert.match(changelogProblem('# Changelog\n\n## [Unreleased]\n', VERSION), /no version heading/);
  });
});

describe('the repository', () => {
  test('has not drifted', () => {
    const err = [];
    const code = main([], { out: () => {}, err: (s) => err.push(s) });
    assert.equal(code, 0, err.join('\n'));
  });
});
