#!/usr/bin/env node
// Copies the spike logs and the drivers' results into .claude/spikes/logs/,
// where the spike reports read them. On the way it replaces the user folder,
// the user name, the computer name and email addresses, and blanks menu items
// that look like file names (Recent Files) or name the person's own
// workspaces, and document names in window titles, so no personal path,
// address or document name is kept. The S2
// dialog pictures stay in build/spikes/dialogs: they can show account and
// preference details.
//
//   node modules/spike-probes/drivers/collect-logs.mjs [--logs <folder>] [--dry-run]

import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { homedir, hostname, userInfo } from 'node:os';
import { basename, dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const RESULTS = /^(S[1-6]-[A-Za-z0-9-]+\.(json|jsonl)|S[1-6]-host-settings\.json)$/;
const LEFT_OUT = new Set(['S2-plan.json', 'S2-command-info.json']); // derived from Adobe's header
const FILE_NAME = /\.(ai|ait|eps|pdf|svg|svgz|png|jpe?g|psd|tiff?|gif|ase|aco|indd|idml)$/i;
// A document window's title starts with its file name: "Brand Poster.ai* @ 50 % (RGB/Preview)".
const DOC_TITLE = /^(.+?\.(?:ai|ait|eps|pdf|svg|svgz))(\*?) @ /i;

function escapeRegExp(text) {
  return text.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
}

export function makeScrubber({ home, user, computer }) {
  const variants = new Set();
  for (const h of [home, home.replace(/\\/g, '/')]) {
    variants.add(h);
    variants.add(h.replace(/\\/g, '\\\\')); // as JSON writes it
  }
  const patterns = [...variants]
    .filter(Boolean)
    .sort((a, b) => b.length - a.length)
    .map((v) => [new RegExp(escapeRegExp(v), 'gi'), v.includes('/') ? 'C:/Users/you' : v.includes('\\\\') ? 'C:\\\\Users\\\\you' : 'C:\\Users\\you']);
  if (user && user.length > 2) patterns.push([new RegExp(`\\b${escapeRegExp(user)}\\b`, 'gi'), 'you']);
  if (computer && computer.length > 2) patterns.push([new RegExp(`\\b${escapeRegExp(computer)}\\b`, 'gi'), 'computer']);
  patterns.push([/[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}/g, 'someone@example.com']);
  // Workspace files carry the names people give their workspaces.
  patterns.push([/(Workspaces(?:\\{1,2}|\/))[^"\\/]+/g, '$1<workspace>']);
  return (text) => patterns.reduce((t, [re, to]) => t.replace(re, to), text);
}

// Windows anywhere in a record (S1 and S4 keep them as { class, text, ... }).
function scrubWindows(value) {
  if (!value || typeof value !== 'object') return;
  if (typeof value.class === 'string' && typeof value.text === 'string') {
    value.text = value.text.replace(DOC_TITLE, '<file name>$2 @ ');
  }
  for (const child of Object.values(value)) scrubWindows(child);
}

// A JSON line from a probe log: menu items named like files lose their text,
// and so do document names in window titles.
export function scrubRecord(line) {
  let record;
  try {
    record = JSON.parse(line);
  } catch {
    return line;
  }
  scrubWindows(record);
  if (record && record.event === 'menuItem' && typeof record.text === 'string') {
    if (FILE_NAME.test(record.text.trim())) record.text = '<file name>';
    else if (/Workspaces?Custom/i.test(record.group || '')) record.text = '<workspace>';
  }
  return JSON.stringify(record);
}

function defaultLogs() {
  if (process.platform === 'win32') return join(process.env.LOCALAPPDATA || '', 'illustrator-powertoys', 'logs', 'spikes');
  return join(homedir(), 'Library', 'Logs', 'illustrator-powertoys', 'spikes');
}

function main(argv) {
  const here = dirname(fileURLToPath(import.meta.url));
  const repo = resolve(here, '../../..');
  let logs = defaultLogs();
  let dryRun = false;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--logs') logs = resolve(argv[++i]);
    else if (argv[i] === '--dry-run') dryRun = true;
  }
  const out = join(repo, '.claude', 'spikes', 'logs');
  const scrub = makeScrubber({ home: homedir(), user: userInfo().username, computer: hostname() });
  const sources = [];
  if (existsSync(logs)) for (const f of readdirSync(logs)) if (/\.jsonl$/.test(f)) sources.push(join(logs, f));
  const results = join(repo, 'build', 'spikes');
  if (existsSync(results)) for (const f of readdirSync(results)) if (RESULTS.test(f) && !LEFT_OUT.has(f)) sources.push(join(results, f));
  if (!dryRun) mkdirSync(out, { recursive: true });
  for (const source of sources) {
    const name = basename(source);
    const text = readFileSync(source, 'utf8');
    const lines = name.endsWith('.jsonl') ? text.split('\n').map((l) => (l ? scrubRecord(l) : l)).join('\n') : text;
    if (!dryRun) writeFileSync(join(out, name), scrub(lines));
    console.log(`${dryRun ? 'Would copy' : 'Copied'} ${name}`);
  }
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
