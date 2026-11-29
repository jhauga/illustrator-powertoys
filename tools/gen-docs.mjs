#!/usr/bin/env node
// Keeps the documentation in step with the modules and the README:
//
//   - the module tables in README.md and docs/README.md, from each
//     module.json's name, summary, docs slug and defaultEnabled;
//   - docs/install.md's copy of README.md's Getting Started;
//   - docs/quickstart.md and docs/cheatsheet.md, the site's copies of
//     QUICKSTART.md and CHEATSHEET.md;
//   - docs/_data/menu.yml, the site's side menu.
//
//   node tools/gen-docs.mjs            writes them
//   node tools/gen-docs.mjs --check    exit 1 when any is out of date, a module
//                                      lacks a page, a page lacks a required
//                                      heading, or README.md does not open
//                                      with Getting Started
//
// Links copied from the repository's root into docs/ are rewritten: a page
// in docs/ by its path there, anything else to the file on GitHub.

import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, posix, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

import { REPOSITORY } from '../ui/shared/links.js';

export const CORE = {
  id: 'core',
  slug: 'powertoys-settings',
  name: 'PowerToys Settings',
  summary: "The module system and its settings window, opened from Illustrator's Preferences menu.",
  starts: 'Always',
};

const PAGES = [
  ['', 'module.md'],
  ['_quickstart', 'module_quickstart.md'],
  ['_cheatsheet', 'module_cheatsheet.md'],
];

// The core first, then every module with docs, by name.
export function readEntries(root) {
  const entries = [];
  for (const dir of readdirSync(join(root, 'modules'))) {
    const file = join(root, 'modules', dir, 'module.json');
    if (dir.startsWith('_') || !existsSync(file)) continue;
    const m = JSON.parse(readFileSync(file, 'utf8'));
    if (!m.docs || m.id === 'spike-probes') continue;
    entries.push({ id: m.id, slug: m.docs, name: m.name, summary: m.summary, starts: m.defaultEnabled ? 'On' : 'Off' });
  }
  entries.sort((a, b) => a.name.localeCompare(b.name));
  return [CORE, ...entries];
}

export function modulesTable(entries, prefix) {
  const cell = (text) => String(text).replace(/\|/g, '\\|');
  return [
    '| Module | What it does | Starts | Docs |',
    '| --- | --- | --- | --- |',
    ...entries.map((e) => `| ${cell(e.name)} | ${cell(e.summary)} | ${e.starts} | [Guide](${prefix}${e.slug}.md), ` +
      `[quickstart](${prefix}${e.slug}_quickstart.md), [cheatsheet](${prefix}${e.slug}_cheatsheet.md) |`),
  ].join('\n');
}

// The text between <!-- name:start --> and <!-- name:end -->, replaced, with
// an empty line on each side: kramdown, which builds the site, takes a table
// or heading right under a comment for part of the comment's block.
export function replaceRegion(text, name, body) {
  const start = `<!-- ${name}:start -->`;
  const end = `<!-- ${name}:end -->`;
  const a = text.indexOf(start);
  const b = text.indexOf(end);
  if (a === -1 || b === -1 || b < a) throw new Error(`no ${start} ... ${end} region`);
  return `${text.slice(0, a + start.length)}\n\n${body}\n\n${text.slice(b)}`;
}

// A level 2 section's body, without its heading.
export function section(text, heading) {
  const lines = text.split(/\r?\n/);
  const start = lines.findIndex((l) => l === `## ${heading}`);
  if (start === -1) throw new Error(`no "## ${heading}" section`);
  let end = lines.length;
  for (let i = start + 1; i < lines.length; i++) {
    if (/^## /.test(lines[i])) { end = i; break; }
  }
  return lines.slice(start + 1, end).join('\n').trim();
}

// Relative links in Markdown written in `from` (a folder of the repository),
// for a page in `to`: pages in docs/ by their path from there, everything
// else as the file on GitHub. Links outside code spans and fences only.
export function rewriteLinks(markdown, from, to, repository = REPOSITORY) {
  let fenced = false;
  return markdown.split('\n').map((line) => {
    if (/^\s*```/.test(line)) {
      fenced = !fenced;
      return line;
    }
    if (fenced) return line;
    return line.split(/(`[^`]*`)/).map((part) => (part.startsWith('`') ? part : part.replace(/\]\(([^)\s]+)\)/g, (all, href) => {
      if (/^([a-z][a-z0-9+.-]*:|#|\/)/i.test(href)) return all;
      const [path, hash = ''] = href.split(/(?=#)/);
      const target = posix.normalize(posix.join(from, path));
      if (target.startsWith('docs/') || (to === 'docs' && target === 'docs')) {
        return `](${posix.relative(to, target) || '.'}${hash})`;
      }
      return `](${repository}/blob/main/${target}${hash})`;
    }))).join('');
  }).join('\n');
}

// One heading level less: a level 3 section becomes level 2 on its own page.
export function promoteHeadings(markdown) {
  let fenced = false;
  return markdown.split('\n').map((line) => {
    if (/^\s*```/.test(line)) fenced = !fenced;
    return !fenced && /^###+ /.test(line) ? line.slice(1) : line;
  }).join('\n');
}

const COPY_NOTE = (source) => `<!-- Written by tools/gen-docs.mjs from ${source}: edit that file. -->`;

function siteCopy(root, source) {
  // The note goes under the title: the site takes a page's title from a
  // heading that opens it.
  const [title, ...rest] = rewriteLinks(readFileSync(join(root, source), 'utf8').replace(/\r\n/g, '\n'), '', 'docs').trim().split('\n');
  return `${title}\n\n${COPY_NOTE(source)}\n${rest.join('\n')}\n`;
}

export function menu(entries) {
  const q = (s) => JSON.stringify(s);
  const lines = [
    '# Written by tools/gen-docs.mjs from each module.json: run it again rather than editing this.',
    '- title: Start',
    '  items:',
    '    - { title: Home, url: / }',
    '    - { title: Install, url: /install.html }',
    '    - { title: Quickstart, url: /quickstart.html }',
    '    - { title: Cheatsheet, url: /cheatsheet.html }',
    '- title: Modules',
    '  items:',
  ];
  for (const e of entries) {
    lines.push(`    - title: ${q(e.name)}`, `      url: /${e.slug}.html`, '      children:',
      `        - { title: Quickstart, url: /${e.slug}_quickstart.html }`,
      `        - { title: Cheatsheet, url: /${e.slug}_cheatsheet.html }`);
  }
  lines.push(
    '- title: Project',
    '  items:',
    '    - { title: Adding a module, url: /module-authoring.html }',
    '    - { title: Versioning, url: /versioning.html }',
    `    - { title: Changelog, url: ${q(`${REPOSITORY}/blob/main/CHANGELOG.md`)}, external: true }`,
    `    - { title: Repository, url: ${q(REPOSITORY)}, external: true }`,
  );
  return `${lines.join('\n')}\n`;
}

// Every generated file and what it should hold.
export function outputs(root) {
  const read = (p) => readFileSync(join(root, p), 'utf8');
  const entries = readEntries(root);
  const readme = read('README.md');
  const install = read('docs/install.md');
  const gettingStarted = promoteHeadings(rewriteLinks(section(readme.replace(/\r\n/g, '\n'), 'Getting Started'), '', 'docs'));
  return new Map([
    ['README.md', replaceRegion(readme, 'modules', modulesTable(entries, 'docs/'))],
    ['docs/README.md', replaceRegion(read('docs/README.md'), 'modules', modulesTable(entries, ''))],
    ['docs/install.md', replaceRegion(install, 'getting-started', gettingStarted)],
    ['docs/quickstart.md', siteCopy(root, 'QUICKSTART.md')],
    ['docs/cheatsheet.md', siteCopy(root, 'CHEATSHEET.md')],
    ['docs/_data/menu.yml', menu(entries)],
  ]);
}

function requiredHeadings(root, template) {
  return readFileSync(join(root, 'docs', '_templates', template), 'utf8').split(/\r?\n/).filter((l) => /^## /.test(l));
}

export function check(root) {
  const problems = [];
  for (const [file, want] of outputs(root)) {
    const path = join(root, file);
    const have = existsSync(path) ? readFileSync(path, 'utf8') : null;
    if (have !== want) problems.push(`${file} is out of date: run node tools/gen-docs.mjs`);
  }
  for (const e of readEntries(root)) {
    for (const [suffix, template] of PAGES) {
      const file = `docs/${e.slug}${suffix}.md`;
      if (!existsSync(join(root, file))) {
        problems.push(`${file} is missing: copy docs/_templates/${template}`);
        continue;
      }
      const lines = readFileSync(join(root, file), 'utf8').split(/\r?\n/);
      for (const heading of requiredHeadings(root, template)) {
        if (!lines.includes(heading)) problems.push(`${file} lacks the heading "${heading}"`);
      }
    }
  }
  const firstH2 = readFileSync(join(root, 'README.md'), 'utf8').split(/\r?\n/).find((l) => /^## /.test(l));
  if (firstH2 !== '## Getting Started') problems.push(`README.md's first level 2 heading is "${firstH2}", not "## Getting Started"`);
  return problems;
}

export function main(argv, io = { out: console.log, err: console.error }) {
  const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
  const checking = argv.includes('--check');
  const unknown = argv.filter((a) => a !== '--check');
  if (unknown.length) {
    io.err(`gen-docs: unknown argument ${unknown[0]}`);
    return 2;
  }
  try {
    if (checking) {
      const problems = check(root);
      for (const p of problems) io.err(p);
      if (problems.length) return 1;
      io.out('gen-docs: the docs are current');
      return 0;
    }
    for (const [file, text] of outputs(root)) {
      const path = join(root, file);
      if (!existsSync(path) || readFileSync(path, 'utf8') !== text) {
        mkdirSync(dirname(path), { recursive: true });
        writeFileSync(path, text);
        io.out(`Wrote ${file}`);
      }
    }
    return 0;
  } catch (error) {
    io.err(`gen-docs: ${error.message}`);
    return 1;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
