#!/usr/bin/env node
// Spike S2, shortcuts: which key combinations Illustrator's default set
// leaves free, among candidates for the Command Palette and Color Copy,
// minus the ones the operating system keeps for itself.
//
//   node modules/spike-probes/drivers/S2-shortcuts.mjs [--kys <file>] [--out <file.json>]
//
// The default set is "Illustrator Defaults.kys" in Illustrator's Presets
// folder: a text file of /<command> { /Modifiers <bits> /Key <code> } entries,
// where the bits are 64 Ctrl (Cmd on macOS), 128 Alt (Option), 32 Shift.

import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { dirname } from 'node:path';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const MOD = { Ctrl: 64, Alt: 128, Shift: 32 };

export function parseKys(text) {
  const taken = new Map(); // "mods:key" -> [commands]
  const entry = /\/([^\s{]+(?:\\ [^\s{]+)*)\s*\{\s*\/Context\s+(\d+)\s*\/Modifiers\s+(\d+)\s*\/Represent\s+(\d+)\s*\/Key\s+(\d+)\s*\}/g;
  let m;
  while ((m = entry.exec(text))) {
    const [, rawName, , mods, , key] = m;
    if (Number(key) === 0) continue; // no shortcut
    const name = rawName.replace(/\\ /g, ' ');
    const id = `${Number(mods)}:${Number(key)}`;
    if (!taken.has(id)) taken.set(id, []);
    taken.get(id).push(name);
  }
  return taken;
}

export function comboId(keys) {
  let mods = 0;
  let key = null;
  for (const k of keys) {
    if (MOD[k]) mods |= MOD[k];
    else key = k;
  }
  const named = { Space: 32 };
  const code = key.length === 1 ? key.toUpperCase().charCodeAt(0) : named[key] ?? null;
  return code === null ? null : `${mods}:${code}`;
}

// Combinations the systems keep (Windows and macOS), by canonical name.
const RESERVED = [
  ['Ctrl', 'Alt', 'Delete'], ['Alt', 'Tab'], ['Ctrl', 'Shift', 'Esc'],
  ['Ctrl', 'Space'], ['Ctrl', 'Alt', 'Space'], ['Ctrl', 'Shift', 'Space'],
];

export const CANDIDATES = [
  ['Ctrl', 'Shift', 'K'], ['Ctrl', 'Alt', 'P'], ['Ctrl', 'Shift', 'Alt', 'P'], ['Ctrl', 'Alt', 'Shift', 'K'],
  ['Ctrl', 'Shift', 'Alt', 'Space'], ['Ctrl', 'Shift', '1'], ['Ctrl', 'Shift', '2'], ['Ctrl', 'Alt', '1'],
  ['Ctrl', 'Alt', '2'], ['Ctrl', 'Alt', '9'], ['Ctrl', 'Shift', '9'], ['Ctrl', 'Alt', 'Shift', '9'],
  ['Ctrl', 'Alt', 'Shift', '0'], ['Ctrl', 'Alt', 'Shift', 'C'], ['Ctrl', 'Alt', 'Shift', 'X'],
  ['Ctrl', 'Alt', 'Q'], ['Ctrl', 'Alt', 'Shift', 'Q'], ['Ctrl', 'Shift', 'Y'], ['Ctrl', 'Alt', 'Y'],
];

export function check(text, candidates = CANDIDATES) {
  const taken = parseKys(text);
  return candidates.map((keys) => {
    const id = comboId(keys);
    const reserved = RESERVED.some((r) => r.length === keys.length && r.every((k) => keys.includes(k)));
    const usedBy = id ? taken.get(id) || [] : [];
    return { keys, combo: keys.join(' + '), free: !reserved && usedBy.length === 0, usedBy, reserved };
  });
}

function main(argv) {
  let kys = 'C:/Program Files/Adobe/Adobe Illustrator 2026/Presets/en_US/Keyboard Shortcuts/Illustrator Defaults.kys';
  let out = null;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--kys') kys = argv[++i];
    else if (argv[i] === '--out') out = argv[++i];
  }
  const text = readFileSync(kys, 'latin1');
  const results = check(text);
  const report = { kys, takenCombos: parseKys(text).size, candidates: results };
  const json = JSON.stringify(report, null, 2);
  if (out) {
    mkdirSync(dirname(out), { recursive: true });
    writeFileSync(out, json + '\n');
  }
  for (const r of results) console.log(`${r.free ? 'free ' : 'taken'}  ${r.combo.padEnd(26)} ${r.usedBy.join(', ')}${r.reserved ? '(system)' : ''}`);
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
