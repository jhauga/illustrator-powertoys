#!/usr/bin/env node
// Writes the CEP extension manifest, CSXS/manifest.xml, from
// ui/CSXS/manifest.template.xml, VERSION, and each module's ui.extensions.
//
//   node tools/gen-manifest.mjs                 dist/cep/com.illustratorpowertoys/CSXS/manifest.xml
//   node tools/gen-manifest.mjs --out ui        ui/CSXS/manifest.xml, for the development link
//   node tools/gen-manifest.mjs --spikes        also the spike probes' windows (IPT_SPIKES builds)
//
// A module window in module.json:
//   "ui": { "extensions": [ { "id": "layers", "type": "Panel", "main": "layers-panel/index.html",
//           "menu": "Layers (PowerToys)", "width": 320, "height": 600, "minWidth": 240, "minHeight": 200 } ] }

import { existsSync, mkdirSync, readdirSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

import { deriveFields, readVersionFile } from './version.mjs';

export const BUNDLE_ID = 'com.illustratorpowertoys';
const TYPES = ['Panel', 'Modeless', 'ModalDialog'];

export class ManifestError extends Error {}

function xml(text) {
  return String(text).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
}

function checkExtension(moduleId, ext, seen) {
  const where = `${moduleId}: ui.extensions`;
  if (!ext || typeof ext !== 'object') throw new ManifestError(`${where}: each entry must be an object`);
  if (!/^[a-z][a-z0-9]*(-[a-z0-9]+)*$/.test(ext.id || '')) throw new ManifestError(`${where}: id must be kebab-case`);
  if (ext.id === 'settings' || seen.has(ext.id)) throw new ManifestError(`${where}: id "${ext.id}" is taken`);
  if (!TYPES.includes(ext.type)) throw new ManifestError(`${where}: type must be one of ${TYPES.join(', ')}`);
  const main = ext.main || '';
  if (!/^[A-Za-z0-9_\-/.]+\.html$/.test(main) || main.startsWith('/') || main.split('/').includes('..')) {
    throw new ManifestError(`${where}: main must be a relative path to an .html file inside the bundle`);
  }
  for (const key of ['width', 'height', 'minWidth', 'minHeight']) {
    if (ext[key] !== undefined && !(Number.isInteger(ext[key]) && ext[key] > 0 && ext[key] < 10000)) {
      throw new ManifestError(`${where}: ${key} must be a whole number of pixels`);
    }
  }
  seen.add(ext.id);
}

// A panel's icon in Illustrator's collapsed docks and Window > Extensions:
// PowerToys' switch, for each brightness (made by tools/make-icons.mjs).
const PANEL_ICONS = [
  '          <Icons>',
  '            <Icon Type="Normal">./shared/icons/panel-light.png</Icon>',
  '            <Icon Type="RollOver">./shared/icons/panel-light-hover.png</Icon>',
  '            <Icon Type="DarkNormal">./shared/icons/panel-dark.png</Icon>',
  '            <Icon Type="DarkRollOver">./shared/icons/panel-dark-hover.png</Icon>',
  '          </Icons>',
].join('\n');

function dispatchInfo(ext, numeric) {
  const id = `${BUNDLE_ID}.${ext.id}`;
  const size = (h, w, tag) => (h && w ? `            <${tag}>\n              <Height>${h}</Height>\n              <Width>${w}</Width>\n            </${tag}>\n` : '');
  return {
    entry: `    <Extension Id="${xml(id)}" Version="${numeric}"/>`,
    dispatch: [
      `    <Extension Id="${xml(id)}">`,
      '      <DispatchInfo>',
      '        <Resources>',
      `          <MainPath>./${xml(ext.main)}</MainPath>`,
      '          <CEFCommandLine>',
      '            <Parameter>--allow-file-access-from-files</Parameter>',
      '            <Parameter>--allow-file-access</Parameter>',
      '          </CEFCommandLine>',
      '        </Resources>',
      '        <Lifecycle>',
      `          <AutoVisible>${ext.autoVisible === false ? 'false' : 'true'}</AutoVisible>`,
      '        </Lifecycle>',
      '        <UI>',
      `          <Type>${ext.type}</Type>`,
      ext.menu ? `          <Menu>${xml(ext.menu)}</Menu>` : null,
      '          <Geometry>',
      (size(ext.height, ext.width, 'Size') + size(ext.minHeight, ext.minWidth, 'MinSize')).replace(/\n$/, ''),
      '          </Geometry>',
      ext.type === 'Panel' ? PANEL_ICONS : null,
      '        </UI>',
      '      </DispatchInfo>',
      '    </Extension>',
    ].filter((line) => line !== null && line !== '').join('\n'),
  };
}

// modules: [{ id, ui }] as read from module.json files.
export function buildManifest({ template, version, modules = [] }) {
  const fields = deriveFields(version);
  const seen = new Set();
  const entries = [];
  const dispatches = [];
  for (const m of modules) {
    for (const ext of (m.ui && m.ui.extensions) || []) {
      checkExtension(m.id, ext, seen);
      const info = dispatchInfo(ext, fields.numeric3);
      entries.push(info.entry);
      dispatches.push(info.dispatch);
    }
  }
  return template
    .replaceAll('@VERSION_FULL@', xml(fields.full))
    .replaceAll('@VERSION_NUMERIC@', fields.numeric3)
    .replace('@MODULE_EXTENSION_LIST@\n', entries.length ? `${entries.join('\n')}\n` : '')
    .replace('@MODULE_DISPATCH_INFO_LIST@\n', dispatches.length ? `${dispatches.join('\n')}\n` : '');
}

export function readModules(root, { spikes = false } = {}) {
  const dir = join(root, 'modules');
  if (!existsSync(dir)) return [];
  const modules = [];
  for (const name of readdirSync(dir).sort()) {
    const file = join(dir, name, 'module.json');
    if (name.startsWith('_') || (name === 'spike-probes' && !spikes) || !existsSync(file)) continue;
    const manifest = JSON.parse(readFileSync(file, 'utf8'));
    modules.push({ id: manifest.id, ui: manifest.ui || {} });
  }
  return modules;
}

export function main(argv, io = { out: console.log, err: console.error }) {
  let root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
  let out = null;
  let spikes = false;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--root') root = resolve(argv[++i]);
    else if (argv[i] === '--out') out = argv[++i];
    else if (argv[i] === '--spikes') spikes = true;
    else {
      io.err(`gen-manifest: unknown argument ${argv[i]}`);
      return 2;
    }
  }
  const bundle = resolve(root, out || join('dist', 'cep', BUNDLE_ID));
  try {
    const text = buildManifest({
      template: readFileSync(join(root, 'ui', 'CSXS', 'manifest.template.xml'), 'utf8'),
      version: readVersionFile(root),
      modules: readModules(root, { spikes }),
    });
    const target = join(bundle, 'CSXS', 'manifest.xml');
    mkdirSync(dirname(target), { recursive: true });
    writeFileSync(`${target}.tmp`, text, 'utf8');
    renameSync(`${target}.tmp`, target);
    io.out(`Wrote ${target}`);
    return 0;
  } catch (error) {
    io.err(`gen-manifest: ${error.message}`);
    return 1;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
