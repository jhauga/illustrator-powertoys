import { describe, test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, mkdtempSync, mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

import { buildManifest, main, ManifestError } from '../../tools/gen-manifest.mjs';

const repoTemplate = readFileSync(new URL('../../ui/CSXS/manifest.template.xml', import.meta.url), 'utf8');

describe('the CEP manifest', () => {
  test('carries the target as its numeric version and the full version in a comment', () => {
    const text = buildManifest({ template: repoTemplate, version: '1.0.0-alpha.0.1.0' });
    assert.match(text, /ExtensionBundleVersion="1\.0\.0"/);
    assert.match(text, /Id="com\.illustratorpowertoys\.settings" Version="1\.0\.0"/);
    assert.match(text, /Version 1\.0\.0-alpha\.0\.1\.0\./);
    assert.doesNotMatch(text, /@[A-Z_]+@/);
    assert.match(text, /<Host Name="ILST" Version="\[30\.0,99\.9\]"\/>/);
    assert.match(text, /<RequiredRuntime Name="CSXS" Version="12\.0"\/>/);
  });

  test("adds each module's windows", () => {
    const text = buildManifest({
      template: repoTemplate,
      version: '1.0.0-alpha.0.0.0',
      modules: [{ id: 'custom-layers-panel', ui: { extensions: [
        { id: 'layers', type: 'Panel', main: 'layers-panel/index.html', menu: 'Layers & More', width: 320, height: 600, minWidth: 240, minHeight: 200 },
      ] } }],
    });
    assert.match(text, /<Extension Id="com\.illustratorpowertoys\.layers" Version="1\.0\.0"\/>/);
    assert.match(text, /<MainPath>\.\/layers-panel\/index\.html<\/MainPath>/);
    assert.match(text, /<Type>Panel<\/Type>/);
    assert.match(text, /<Menu>Layers &amp; More<\/Menu>/);
    assert.match(text, /<MinSize>\s*<Height>200<\/Height>\s*<Width>240<\/Width>/);
  });

  test("a panel gets PowerToys' icon for each brightness, other windows none", () => {
    const text = buildManifest({
      template: repoTemplate,
      version: '1.0.0',
      modules: [{ id: 'm', ui: { extensions: [
        { id: 'docked', type: 'Panel', main: 'a.html' },
        { id: 'floating', type: 'Modeless', main: 'b.html' },
      ] } }],
    });
    const docked = text.slice(text.indexOf('<Extension Id="com.illustratorpowertoys.docked">'));
    const floating = text.slice(text.indexOf('<Extension Id="com.illustratorpowertoys.floating">'));
    for (const [type, file] of [['Normal', 'panel-light'], ['RollOver', 'panel-light-hover'], ['DarkNormal', 'panel-dark'], ['DarkRollOver', 'panel-dark-hover']]) {
      assert.match(docked.slice(0, docked.indexOf('</Extension>')), new RegExp(`<Icon Type="${type}">\\./shared/icons/${file}\\.png</Icon>`));
      assert.ok(existsSync(new URL(`../../ui/shared/icons/${file}.png`, import.meta.url)), file);
    }
    assert.doesNotMatch(floating.slice(0, floating.indexOf('</Extension>')), /<Icons>/);
  });

  test('refuses windows it cannot place safely', () => {
    const build = (ext) => buildManifest({ template: repoTemplate, version: '1.0.0', modules: [{ id: 'm', ui: { extensions: [ext] } }] });
    assert.throws(() => build({ id: 'Bad', type: 'Panel', main: 'a.html' }), ManifestError);
    assert.throws(() => build({ id: 'settings', type: 'Panel', main: 'a.html' }), ManifestError);
    assert.throws(() => build({ id: 'a', type: 'Window', main: 'a.html' }), ManifestError);
    assert.throws(() => build({ id: 'a', type: 'Panel', main: '../outside.html' }), ManifestError);
    assert.throws(() => build({ id: 'a', type: 'Panel', main: '/abs.html' }), ManifestError);
    assert.throws(() => build({ id: 'a', type: 'Panel', main: 'a.html', width: -1 }), ManifestError);
  });

  test('the command writes CSXS/manifest.xml under --out', () => {
    const root = mkdtempSync(join(tmpdir(), 'ipt-manifest-'));
    try {
      writeFileSync(join(root, 'VERSION'), '1.2.3-beta.0.0.1\n');
      mkdirSync(join(root, 'ui', 'CSXS'), { recursive: true });
      writeFileSync(join(root, 'ui', 'CSXS', 'manifest.template.xml'), repoTemplate);
      mkdirSync(join(root, 'modules', '_template'), { recursive: true });
      writeFileSync(join(root, 'modules', '_template', 'module.json'),
        JSON.stringify({ id: 'template', ui: { extensions: [{ id: 'never', type: 'Panel', main: 'x.html' }] } }));
      const lines = [];
      assert.equal(main(['--root', root, '--out', 'out'], { out: (s) => lines.push(s), err: (s) => lines.push(s) }), 0, lines.join('\n'));
      const text = readFileSync(join(root, 'out', 'CSXS', 'manifest.xml'), 'utf8');
      assert.match(text, /ExtensionBundleVersion="1\.2\.3"/);
      assert.doesNotMatch(text, /never/); // _template is not shipped
    } finally {
      rmSync(root, { recursive: true, force: true });
    }
  });

  test('the spike probes\' windows are listed only with --spikes', () => {
    const root = mkdtempSync(join(tmpdir(), 'ipt-manifest-'));
    try {
      writeFileSync(join(root, 'VERSION'), '1.2.3-beta.0.0.1\n');
      mkdirSync(join(root, 'ui', 'CSXS'), { recursive: true });
      writeFileSync(join(root, 'ui', 'CSXS', 'manifest.template.xml'), repoTemplate);
      mkdirSync(join(root, 'modules', 'spike-probes'), { recursive: true });
      writeFileSync(join(root, 'modules', 'spike-probes', 'module.json'),
        JSON.stringify({ id: 'spike-probes', ui: { extensions: [{ id: 'spike-window', type: 'Modeless', main: 'spikes/a.html' }] } }));
      const quiet = { out: () => {}, err: () => {} };
      assert.equal(main(['--root', root, '--out', 'plain'], quiet), 0);
      assert.doesNotMatch(readFileSync(join(root, 'plain', 'CSXS', 'manifest.xml'), 'utf8'), /spike-window/);
      assert.equal(main(['--root', root, '--out', 'spikes', '--spikes'], quiet), 0);
      assert.match(readFileSync(join(root, 'spikes', 'CSXS', 'manifest.xml'), 'utf8'), /com\.illustratorpowertoys\.spike-window/);
    } finally {
      rmSync(root, { recursive: true, force: true });
    }
  });
});
