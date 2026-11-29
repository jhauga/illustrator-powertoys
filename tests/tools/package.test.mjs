import { describe, test } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

import { bundled, fillTemplate, names } from '../../tools/package.mjs';

describe('the CEP bundle', () => {
  test('leaves out what is only for development', () => {
    for (const path of ['.debug', 'package.json', 'spikes', join('spikes', 'bench.js'), join('CSXS', 'manifest.template.xml'),
      join('CSXS', 'manifest.xml'), join('settings', '.DS_Store')]) {
      assert.equal(bundled(path), false, path);
    }
  });

  test('keeps every window and what they share', () => {
    for (const path of ['CSXS', join('settings', 'index.html'), join('shared', 'bridge', 'client.js'),
      join('custom-layers-panel', 'panel.js'), join('command-palette', 'fuzzy.js'), join('swatch-guard', 'settings-page.js')]) {
      assert.equal(bundled(path), true, path);
    }
  });
});

describe('the files in dist', () => {
  test("are named for the version and the system, as README.md's Download table has them", () => {
    assert.deepEqual(names('1.2.0-beta.0.1.0', 'windows'), {
      folder: 'illustrator-powertoys',
      zip: 'illustrator-powertoys-1.2.0-beta.0.1.0-windows-x64.zip',
      setup: 'illustrator-powertoys-1.2.0-beta.0.1.0-windows-x64-setup',
      pkg: 'illustrator-powertoys-1.2.0-beta.0.1.0-windows-x64.pkg',
    });
    assert.equal(names('1.2.0', 'macos').zip, 'illustrator-powertoys-1.2.0-macos-universal.zip');
    assert.equal(names('1.2.0', 'macos').pkg, 'illustrator-powertoys-1.2.0-macos-universal.pkg');
  });
});

describe('INSTALL.txt', () => {
  test('the version is its only placeholder', () => {
    assert.equal(fillTemplate('Illustrator PowerToys {{version}} for Windows', { version: '1.2.0' }),
      'Illustrator PowerToys 1.2.0 for Windows');
    assert.throws(() => fillTemplate('{{date}}', { version: '1.2.0' }), /unknown placeholder \{\{date\}\}/);
  });

  test('both templates fill, and name the folders the zip holds', () => {
    for (const system of ['windows', 'macos']) {
      const text = readFileSync(new URL(`../../installer/${system}/INSTALL.txt`, import.meta.url), 'utf8');
      const filled = fillTemplate(text, { version: '1.2.0' });
      assert.match(filled, /^Illustrator PowerToys 1\.2\.0 for /);
      assert.match(filled, /Plug-ins.illustrator-powertoys/);
      assert.match(filled, /CEP.com\.illustratorpowertoys/);
      assert.doesNotMatch(filled, /\{\{/);
    }
  });
});
