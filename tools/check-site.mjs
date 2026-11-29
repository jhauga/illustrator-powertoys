#!/usr/bin/env node
// Checks the documentation's links.
//
//   node tools/check-site.mjs --local
//       Every relative link and image in docs/*.md, QUICKSTART.md,
//       CHEATSHEET.md and README.md points at a file that is there, and
//       every #anchor at a heading of that page.
//
//   node tools/check-site.mjs https://jhauga.github.io/illustrator-powertoys/
//       The published site: every page reachable from the home page, and
//       every page, stylesheet, script and image they use on the site,
//       answers 200; so does each module's page by the address PowerToys
//       Settings opens (its slug, without .html).
//
// Exit 1 and one line per problem.

import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { dirname, join, posix, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

import { readEntries } from './gen-docs.mjs';

// The id a heading gets, as GitHub and kramdown's GFM mode make it.
export function slug(heading) {
  return heading.trim().toLowerCase()
    .replace(/<[^>]+>/g, '')
    .replace(/[`*_~[\]()]/g, '')
    .replace(/[^\p{L}\p{N}\s-]/gu, '')
    .replace(/\s/g, '-');
}

export function anchors(markdown) {
  const out = new Set();
  let fenced = false;
  for (const line of markdown.split(/\r?\n/)) {
    if (/^\s*```/.test(line)) fenced = !fenced;
    const m = !fenced && /^#{1,6}\s+(.+?)\s*#*$/.exec(line);
    if (m) {
      let id = slug(m[1]);
      for (let n = 1; out.has(id); n++) id = `${slug(m[1])}-${n}`;
      out.add(id);
    }
  }
  return out;
}

// Links and images outside code: [{ href, line }].
export function links(markdown) {
  const found = [];
  let fenced = false;
  markdown.split(/\r?\n/).forEach((line, i) => {
    if (/^\s*```/.test(line)) fenced = !fenced;
    if (fenced) return;
    const text = line.replace(/`[^`]*`/g, '');
    for (const m of text.matchAll(/\]\(([^)\s]+)(?:\s+"[^"]*")?\)/g)) found.push({ href: m[1], line: i + 1 });
  });
  return found;
}

export function checkLocal(root) {
  const problems = [];
  const files = ['README.md', 'QUICKSTART.md', 'CHEATSHEET.md',
    ...readdirSync(join(root, 'docs')).filter((f) => f.endsWith('.md')).map((f) => `docs/${f}`)];
  const cache = new Map();
  const anchorsOf = (file) => {
    if (!cache.has(file)) cache.set(file, anchors(readFileSync(join(root, file), 'utf8')));
    return cache.get(file);
  };
  for (const file of files) {
    for (const { href, line } of links(readFileSync(join(root, file), 'utf8'))) {
      if (/^[a-z][a-z0-9+.-]*:/i.test(href)) continue;
      const [path, hash] = href.split('#');
      const target = path ? posix.normalize(posix.join(posix.dirname(file), path)) : file;
      if (!existsSync(join(root, target))) {
        problems.push(`${file}:${line}: ${href}: there is no ${target}`);
        continue;
      }
      if (hash && target.endsWith('.md') && !anchorsOf(target).has(hash)) {
        problems.push(`${file}:${line}: ${href}: ${target} has no heading #${hash}`);
      }
    }
  }
  return problems;
}

// href and src values in an HTML page.
export function htmlLinks(html) {
  return [...html.matchAll(/\s(?:href|src)="([^"]+)"/g)].map((m) => m[1].replace(/&amp;/g, '&'));
}

export async function checkSite(base, root, { fetchFn = fetch, limit = 400 } = {}) {
  const start = new URL(base.endsWith('/') ? base : `${base}/`);
  const problems = [];
  const seen = new Set();
  const queue = [start.href];
  const inside = (u) => u.origin === start.origin && u.pathname.startsWith(start.pathname);
  for (const e of readEntries(root)) queue.push(new URL(e.slug, start).href);
  while (queue.length && seen.size < limit) {
    const url = queue.shift().replace(/#.*$/, '');
    if (seen.has(url)) continue;
    seen.add(url);
    let response;
    try {
      response = await fetchFn(url, { redirect: 'follow' });
    } catch (error) {
      problems.push(`${url}: ${error.message}`);
      continue;
    }
    if (response.status !== 200) {
      problems.push(`${url}: ${response.status}`);
      continue;
    }
    if (!(response.headers.get('content-type') || '').includes('text/html')) continue;
    for (const href of htmlLinks(await response.text())) {
      let u;
      try {
        u = new URL(href, url);
      } catch {
        problems.push(`${url}: a link that is not an address: ${href}`);
        continue;
      }
      if (inside(u) && !seen.has(u.href.replace(/#.*$/, ''))) queue.push(u.href);
    }
  }
  return { problems, checked: seen.size };
}

export async function main(argv, io = { out: console.log, err: console.error }) {
  const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
  if (argv[0] === '--local' && argv.length === 1) {
    const problems = checkLocal(root);
    for (const p of problems) io.err(p);
    if (problems.length) return 1;
    io.out('check-site: every link in the docs points at something');
    return 0;
  }
  if (argv.length === 1 && /^https?:\/\//.test(argv[0])) {
    const { problems, checked } = await checkSite(argv[0], root);
    for (const p of problems) io.err(p);
    if (problems.length) return 1;
    io.out(`check-site: ${checked} addresses answer 200`);
    return 0;
  }
  io.err('usage: node tools/check-site.mjs --local | <site address>');
  return 2;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = await main(process.argv.slice(2));
}
