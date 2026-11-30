import { describe, test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';

import { PLATFORMS, bundled, fillTemplate, names } from '../../tools/package.mjs';

describe('the CEP bundle', () => {
  test('leaves out what is only for development', () => {
    for (const path of ['.debug', 'package.json', 'spikes', join('spikes', 'bench.js'), join('CSXS', 'manifest.template.xml'),
      join('CSXS', 'manifest.xml'), join('settings', '.DS_Store'), 'META-INF', join('META-INF', 'signatures.xml'), 'mimetype']) {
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

  test('names every script the zip carries, and each one is there', () => {
    for (const [system, p] of Object.entries(PLATFORMS)) {
      const text = readFileSync(new URL(`../../installer/${p.installer}/INSTALL.txt`, import.meta.url), 'utf8');
      for (const script of p.scripts) {
        assert.ok(existsSync(new URL(`../../installer/${p.installer}/${script}`, import.meta.url)), `${system}: ${script}`);
        if (!script.endsWith('.ps1')) assert.match(text, new RegExp(script.replace('.', '\\.')), `${system}: INSTALL.txt names ${script}`);
      }
    }
  });
});

describe('the install scripts', () => {
  test('the Windows ones have CRLF line ends, as cmd.exe needs, and the macOS ones LF', () => {
    for (const [p, script] of [['windows', 'install.cmd'], ['windows', 'uninstall.cmd'], ['windows', 'install.ps1'],
      ['macos', 'install.sh'], ['macos', 'uninstall.sh']]) {
      const text = readFileSync(new URL(`../../installer/${p}/${script}`, import.meta.url), 'utf8');
      const lone = text.replace(/\r\n/g, '').includes('\n');
      if (p === 'windows') assert.equal(lone, false, `${script} has a line that ends in LF only`);
      else assert.equal(text.includes('\r'), false, `${script} has a CR`);
    }
  });

  test('install for every Illustrator tested, 2026 and 2027, by default', () => {
    const ps1 = readFileSync(new URL('../../installer/windows/install.ps1', import.meta.url), 'utf8');
    const sh = readFileSync(new URL('../../installer/macos/install.sh', import.meta.url), 'utf8');
    assert.match(ps1, /\$Tested = @\('2026', '2027'\)/);
    assert.match(sh, /^tested="2026 2027"$/m);
  });
});
