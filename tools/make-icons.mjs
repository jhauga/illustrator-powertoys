#!/usr/bin/env node
// Makes the raster icons from their SVG sources, through a headless Chrome
// or Edge (its own SVG renderer, at exact pixel sizes):
//
//   ui/shared/icons/panel-{light,dark}[-hover][@2x].png   from ui/shared/icons/panel.svg
//   installer/windows/illustrator-powertoys.ico          from favicon.svg, 16 to 256 px
//
//   node tools/make-icons.mjs        CHROME names the browser when it is not found
//
// Run it after changing either SVG, and commit what it writes.

import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');

// Illustrator's panel icons are one color: muted at rest, the text color on
// hover (the UI kit's --text-muted and --text for each brightness).
export const PANEL_COLORS = {
  'panel-light': '#4f5a65',
  'panel-light-hover': '#1f2328',
  'panel-dark': '#aab1ba',
  'panel-dark-hover': '#e8eaed',
};
export const ICO_SIZES = [16, 24, 32, 48, 64, 128, 256];

function findBrowser() {
  const candidates = [
    process.env.CHROME,
    'C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe',
    'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe',
    '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
    '/usr/bin/google-chrome',
    '/usr/bin/chromium',
  ].filter(Boolean);
  const found = candidates.find((c) => existsSync(c));
  if (!found) throw new Error('no Chrome or Edge found; set CHROME to one');
  return found;
}

// An ICO file holding PNG images, one per size (Windows Vista and later).
export function buildIco(images) {
  const header = Buffer.alloc(6 + 16 * images.length);
  header.writeUInt16LE(0, 0);
  header.writeUInt16LE(1, 2);
  header.writeUInt16LE(images.length, 4);
  let offset = header.length;
  images.forEach(({ size, png }, i) => {
    const at = 6 + 16 * i;
    header.writeUInt8(size >= 256 ? 0 : size, at);
    header.writeUInt8(size >= 256 ? 0 : size, at + 1);
    header.writeUInt8(0, at + 2);
    header.writeUInt8(0, at + 3);
    header.writeUInt16LE(1, at + 4);
    header.writeUInt16LE(32, at + 6);
    header.writeUInt32LE(png.length, at + 8);
    header.writeUInt32LE(offset, at + 12);
    offset += png.length;
  });
  return Buffer.concat([header, ...images.map((i) => i.png)]);
}

function render(browser, work, svg, size, out) {
  const page = join(work, 'page.html');
  const sized = svg.replace(/<svg\b[^>]*>/, (tag) => tag.replace(/\s(width|height)="[^"]*"/g, '')
    .replace(/^<svg/, `<svg style="display:block" width="${size}" height="${size}"`));
  writeFileSync(page, `<!doctype html><html><body style="margin:0;background:transparent">${sized}</body></html>`);
  rmSync(out, { force: true });
  execFileSync(browser, ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
    '--force-device-scale-factor=1', `--window-size=${size},${size}`, `--screenshot=${out}`, `--user-data-dir=${join(work, 'profile')}`,
    pathToFileURL(page).href], { stdio: 'ignore' });
  if (!existsSync(out)) throw new Error(`the browser wrote no ${out}`);
}

export function main() {
  const browser = findBrowser();
  const work = mkdtempSync(join(tmpdir(), 'ipt-icons-'));
  try {
    const glyph = readFileSync(join(root, 'ui', 'shared', 'icons', 'panel.svg'), 'utf8');
    for (const [name, color] of Object.entries(PANEL_COLORS)) {
      const svg = glyph.replaceAll('currentColor', color);
      for (const [size, suffix] of [[23, ''], [46, '@2x']]) {
        const out = join(root, 'ui', 'shared', 'icons', `${name}${suffix}.png`);
        render(browser, work, svg, size, out);
        console.log(`Wrote ${out}`);
      }
    }
    const favicon = readFileSync(join(root, 'favicon.svg'), 'utf8');
    const images = ICO_SIZES.map((size) => {
      const out = join(work, `ico-${size}.png`);
      render(browser, work, favicon, size, out);
      return { size, png: readFileSync(out) };
    });
    const ico = join(root, 'installer', 'windows', 'illustrator-powertoys.ico');
    writeFileSync(ico, buildIco(images));
    console.log(`Wrote ${ico}`);
    return 0;
  } finally {
    rmSync(work, { recursive: true, force: true });
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  try {
    process.exitCode = main();
  } catch (error) {
    console.error(`make-icons: ${error.message}`);
    process.exitCode = 1;
  }
}
