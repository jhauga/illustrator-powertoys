#!/usr/bin/env node
// Spike S2: a draft catalog of Illustrator's menu command ids, the strings
// app.executeMenuCommand takes, with each one's menu path, from the SDK's
// AIMenuCommandString.h. The header is Adobe's, so the draft is written under
// build/ and never committed; the Command Palette decides how a catalog
// ships.
//
//   node modules/spike-probes/drivers/S2-catalog.mjs [--sdk <root>] [--out <file.json>]
//   node modules/spike-probes/drivers/S2-catalog.mjs --plan <command-info.json> --out <plan.json>
//
// --plan joins the catalog with the ids and labels the core's command manager
// gave (spike-probes.s2.commandInfo) and marks what the sweep skips.

import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

export function parseHeader(text) {
  const commands = [];
  const block = /@ingroup MenuCommand\s+([^\n]*?)\s*\*\/\s*#define\s+(k\w+CommandStr)\s+"([^"]*)"/g;
  let m;
  while ((m = block.exec(text))) {
    const [, path, constant, id] = m;
    const top = path.split(':')[0].trim();
    commands.push({ id, path: path.trim(), top: top === 'Effetc' ? 'Effect' : top, constant });
  }
  return commands;
}

// Commands the sweep never runs: they close, save, print, quit, leave
// Illustrator, or change the workspace.
const NEVER = new Set([
  'new', 'newFromTemplate', 'open', 'close', 'closeAll', 'save', 'saveas', 'saveacopy', 'saveastemplate',
  'Adobe AI Save Selected Slices', 'revert', 'place', 'export', 'exportForScreens', 'Export Selection',
  'Print', 'quit', 'Adobe Bridge Browse', 'Adobe AI Device center', 'share', 'Package Menu Item',
  'ai_browse_for_script', 'document', 'File Info', 'KBSC Menu Item', 'Adobe Color Settings',
  'Adobe Update Link', 'Adobe Exit', 'Adobe Save For Web', 'Adobe Legacy Export',
  // Open another application, run or stop scripts, or batch actions.
  'EditOriginal Menu Item', 'Edit Original Object', 'Last AAT Menu Item', 'Abort AAT Menu Item',
  'Adobe Actions Batch', 'Adobe Update Link Shortcut',
]);

export function skipReason(command, label = '') {
  if (NEVER.has(command.id)) return 'closes, saves, prints, quits or leaves Illustrator';
  if (command.top === 'Help') return 'Help: opens a browser or a dialog';
  if (command.top === 'File' && !/^doc-color-/.test(command.id)) return 'File: dialogs and saves';
  if (/workspace/i.test(command.path) || /workspace/i.test(command.id)) return 'changes the workspace';
  // The first runs showed these open a dialog that is not a Windows dialog,
  // so the watchdog can only end Illustrator; the first ones are recorded.
  if (/^Live PSAdapter_plugin_/.test(command.id)) return 'Photoshop effect: its own dialog, seen to hang';
  if (/(\.\.\.|\u2026)\s*$/.test(label)) return 'dialog (label ends with an ellipsis)';
  return null;
}

// Toggles are run twice, so a panel or view setting ends as it started.
export function runsTwice(command) {
  return command.top === 'View' || command.top === 'Window';
}

export function buildPlan(commands, info) {
  const byName = new Map(info.map((row) => [row.name, row]));
  return commands.map((c) => {
    const row = byName.get(c.id) || {};
    const label = row.label || '';
    return { ...c, label, commandId: row.commandId || 0, lookupError: row.lookupError ?? null,
      skip: skipReason(c, label), twice: runsTwice(c) };
  });
}

function main(argv) {
  const here = dirname(fileURLToPath(import.meta.url));
  let sdk = process.env.AI_SDK_ROOT || 'C:/SDKs/Illustrator 2026 SDK';
  let out = resolve(here, '../../../build/spikes/menu-commands.json');
  let plan = null;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--sdk') sdk = argv[++i];
    else if (argv[i] === '--out') out = resolve(argv[++i]);
    else if (argv[i] === '--plan') plan = resolve(argv[++i]);
  }
  if (plan) {
    const catalog = JSON.parse(readFileSync(resolve(here, '../../../build/spikes/menu-commands.json'), 'utf8'));
    const info = JSON.parse(readFileSync(plan, 'utf8').replace(/^\uFEFF/, ''));
    const rows = buildPlan(catalog.commands, info.commands || info);
    writeFileSync(out, JSON.stringify(rows, null, 2) + '\n');
    console.log(`Wrote ${rows.length} rows (${rows.filter((r) => !r.skip).length} to run) to ${out}`);
    return 0;
  }
  const header = join(sdk, 'illustratorapi', 'illustrator', 'AIMenuCommandString.h');
  const commands = parseHeader(readFileSync(header, 'utf8'));
  mkdirSync(dirname(out), { recursive: true });
  writeFileSync(out, JSON.stringify({ source: 'AIMenuCommandString.h', count: commands.length, commands }, null, 2) + '\n');
  console.log(`Wrote ${commands.length} commands to ${out}`);
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
