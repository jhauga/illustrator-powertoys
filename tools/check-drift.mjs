#!/usr/bin/env node
// Checks that the repository has not drifted from its own rules:
//
//   - the version: VERSION is the one source. Its literal appears in no other
//     tracked file but CHANGELOG.md, whose newest heading must be it.
//     Planning files (TODO.md, TODO-archive.md, .claude/) and tests, which
//     use versions as data and keep the results of past builds, are not
//     looked at.
//   - no en dash or em dash (U+2013, U+2014) in any tracked text file.
//   - generated files can be made: the CEP manifest from VERSION and every
//     module.json (gen-docs.mjs --check covers the docs).
//
//   node tools/check-drift.mjs              exit 1 and one line per problem
//   node tools/check-drift.mjs --root <dir>

import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

import { buildManifest, readModules } from './gen-manifest.mjs';
import { newestChangelogVersion, readVersionFile } from './version.mjs';

const BINARY = /\.(png|jpe?g|gif|ico|icns|webp|ai|aip|pdf|zip|zxp|exe|dll|lib|pdb|p12|pfx|woff2?|ttf|otf)$/i;

// Paths where a version literal is data or history, not drift.
export function versionExempt(path) {
  return path === 'VERSION' || path === 'CHANGELOG.md' || path === 'TODO.md' || path === 'TODO-archive.md' ||
    path.startsWith('.claude/') || path.startsWith('tests/') || /^modules\/[^/]+\/tests\//.test(path) ||
    /\.test\.m?js$/.test(path);
}

export function isText(path, bytes) {
  if (BINARY.test(path)) return false;
  return !bytes.subarray(0, 8000).includes(0);
}

// [{ path, line }] for each line holding the version, outside the exempt paths.
export function findVersionLiterals(files, version) {
  const found = [];
  for (const { path, text } of files) {
    if (versionExempt(path)) continue;
    text.split(/\r?\n/).forEach((line, i) => {
      if (line.includes(version)) found.push({ path, line: i + 1 });
    });
  }
  return found;
}

// [{ path, line, char }] for each en dash or em dash.
export function findDashes(files) {
  const found = [];
  for (const { path, text } of files) {
    text.split(/\r?\n/).forEach((line, i) => {
      const m = /[\u2013\u2014]/.exec(line);
      if (m) found.push({ path, line: i + 1, char: m[0] === '\u2013' ? 'en dash' : 'em dash' });
    });
  }
  return found;
}

// A problem, or null, with the changelog's newest heading.
export function changelogProblem(text, version) {
  const newest = newestChangelogVersion(text);
  if (!newest) return 'CHANGELOG.md has no version heading below "## [Unreleased]"';
  if (newest !== version) return `CHANGELOG.md's newest heading is ${newest}, but VERSION is ${version}`;
  return null;
}

export function trackedTextFiles(root) {
  const listed = execFileSync('git', ['ls-files', '-z'], { cwd: root, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
  const files = [];
  for (const path of listed.split('\0').filter(Boolean)) {
    let bytes;
    try {
      bytes = readFileSync(join(root, path));
    } catch {
      continue; // listed but deleted in the working tree
    }
    if (isText(path, bytes)) files.push({ path, text: bytes.toString('utf8') });
  }
  return files;
}

export function check(root) {
  const problems = [];
  const version = readVersionFile(root);
  const files = trackedTextFiles(root);
  for (const f of findVersionLiterals(files, version)) {
    problems.push(`${f.path}:${f.line}: the version ${version} written out; read it from VERSION instead`);
  }
  for (const f of findDashes(files)) {
    problems.push(`${f.path}:${f.line}: an ${f.char}; use a hyphen, a colon, or two sentences`);
  }
  const changelog = files.find((f) => f.path === 'CHANGELOG.md');
  const heading = changelog ? changelogProblem(changelog.text, version) : 'CHANGELOG.md is not tracked';
  if (heading) problems.push(heading);
  try {
    buildManifest({
      template: readFileSync(join(root, 'ui', 'CSXS', 'manifest.template.xml'), 'utf8'),
      version,
      modules: readModules(root),
    });
  } catch (error) {
    problems.push(`the CEP manifest cannot be made: ${error.message}`);
  }
  return problems;
}

export function main(argv, io = { out: console.log, err: console.error }) {
  let root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--root') root = resolve(argv[++i]);
    else {
      io.err(`check-drift: unknown argument ${argv[i]}`);
      return 2;
    }
  }
  let problems;
  try {
    problems = check(root);
  } catch (error) {
    io.err(`check-drift: ${error.message}`);
    return 2;
  }
  for (const p of problems) io.err(p);
  if (problems.length) return 1;
  io.out('check-drift: nothing has drifted');
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
