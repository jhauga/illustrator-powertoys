#!/usr/bin/env node
// Reads, checks and bumps the one version source, VERSION at the repository
// root, and derives the numeric fields that installers and manifests need.
//
//   node tools/version.mjs get
//   node tools/version.mjs check
//   node tools/version.mjs derive
//   node tools/version.mjs bump c | b | a
//   node tools/version.mjs bump stage beta | rc
//   node tools/version.mjs bump release
//   node tools/version.mjs bump target <x.y.z>
//
// Options: --root <dir> (default: the repository holding this script),
//          --date <YYYY-MM-DD> (default: today), --dry-run, --allow-empty.

import { readFileSync, writeFileSync, existsSync, renameSync } from 'node:fs';
import { join, dirname, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

export const VERSION_PATTERN =
  /^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-(alpha|beta|rc)\.(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*))?$/;

const TARGET_PATTERN = /^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)$/;
const STAGES = ['alpha', 'beta', 'rc'];

export class VersionError extends Error {}

export function parseVersion(text) {
  const m = VERSION_PATTERN.exec(text);
  if (!m) {
    throw new VersionError(
      `"${text}" is not a valid version. Expected <x.y.z> or <x.y.z>-<alpha|beta|rc>.<A>.<B>.<C>, ` +
      'for example 1.2.0-beta.0.1.0');
  }
  const v = { major: +m[1], minor: +m[2], patch: +m[3], stage: null, a: 0, b: 0, c: 0 };
  if (m[4]) {
    v.stage = m[5];
    v.a = +m[6];
    v.b = +m[7];
    v.c = +m[8];
  }
  return v;
}

export function formatVersion(v) {
  const target = `${v.major}.${v.minor}.${v.patch}`;
  return v.stage ? `${target}-${v.stage}.${v.a}.${v.b}.${v.c}` : target;
}

// Semver 2.0.0 precedence. Returns a negative number, zero or a positive number.
export function compareVersions(left, right) {
  const l = typeof left === 'string' ? parseVersion(left) : left;
  const r = typeof right === 'string' ? parseVersion(right) : right;
  for (const key of ['major', 'minor', 'patch']) {
    if (l[key] !== r[key]) return l[key] - r[key];
  }
  if (!l.stage && !r.stage) return 0;
  if (!l.stage) return 1;
  if (!r.stage) return -1;
  const li = [l.stage, l.a, l.b, l.c];
  const ri = [r.stage, r.a, r.b, r.c];
  for (let i = 0; i < li.length; i++) {
    const a = li[i];
    const b = ri[i];
    if (a === b) continue;
    if (typeof a === 'number' && typeof b === 'number') return a - b;
    return a < b ? -1 : 1;
  }
  return 0;
}

// Applies one bump rule and returns the new version string.
// kind: 'c' | 'b' | 'a' | 'stage' | 'release' | 'target'
export function bumpVersion(current, kind, arg) {
  const v = parseVersion(current);
  const next = { ...v };
  switch (kind) {
    case 'c':
      if (v.stage) next.c += 1;
      else next.patch += 1;
      break;
    case 'b':
      if (v.stage) { next.b += 1; next.c = 0; }
      else { next.minor += 1; next.patch = 0; }
      break;
    case 'a':
      if (v.stage) { next.a += 1; next.b = 0; next.c = 0; }
      else { next.major += 1; next.minor = 0; next.patch = 0; }
      break;
    case 'stage': {
      if (!STAGES.includes(arg) || arg === 'alpha') {
        throw new VersionError('bump stage takes beta or rc');
      }
      if (!v.stage) {
        throw new VersionError(
          `${current} is a release. Start the next target with "bump target <x.y.z>" instead`);
      }
      if (STAGES.indexOf(arg) <= STAGES.indexOf(v.stage)) {
        throw new VersionError(`${current} is already at ${v.stage}; a stage only moves forward`);
      }
      next.stage = arg;
      next.a = 0; next.b = 0; next.c = 0;
      break;
    }
    case 'release':
      if (v.stage !== 'rc') {
        throw new VersionError(`${current} is not a release candidate; only an rc version is released`);
      }
      next.stage = null;
      next.a = 0; next.b = 0; next.c = 0;
      break;
    case 'target': {
      if (!TARGET_PATTERN.test(arg ?? '')) {
        throw new VersionError('bump target takes a plain x.y.z version, for example 1.1.0');
      }
      const t = parseVersion(arg);
      const currentTarget = { ...v, stage: null };
      if (compareVersions(t, currentTarget) <= 0) {
        throw new VersionError(
          `target ${arg} must be greater than the current target ${formatVersion(currentTarget)}`);
      }
      Object.assign(next, t, { stage: 'alpha', a: 0, b: 0, c: 0 });
      break;
    }
    default:
      throw new VersionError(`unknown bump "${kind}". Use c, b, a, stage, release or target`);
  }
  const result = formatVersion(next);
  if (compareVersions(result, current) <= 0) {
    throw new VersionError(`${result} does not come after ${current}`);
  }
  return result;
}

// The fields that formats accepting numbers only (VERSIONINFO, Info.plist,
// the CEP ExtensionBundleVersion) carry: the target, for every pre-release.
export function deriveFields(version) {
  const v = parseVersion(version);
  const target = `${v.major}.${v.minor}.${v.patch}`;
  return {
    full: version,
    target,
    numeric3: target,
    numeric4: `${target}.0`,
    major: v.major,
    minor: v.minor,
    patch: v.patch,
    stage: v.stage,
    progress: v.stage ? `${v.a}.${v.b}.${v.c}` : null,
    prerelease: Boolean(v.stage),
  };
}

const UNRELEASED_HEADING = /^## \[Unreleased\][ \t]*$/m;

// Moves the notes under "## [Unreleased]" to a new "## [<version>] - <date>"
// heading, and updates the comparison links at the end of the file.
export function rollChangelog(text, previous, version, date, { allowEmpty = false } = {}) {
  const eol = text.includes('\r\n') ? '\r\n' : '\n';
  const lines = text.split(/\r?\n/);
  const start = lines.findIndex((line) => UNRELEASED_HEADING.test(line));
  if (start === -1) {
    throw new VersionError('CHANGELOG.md has no "## [Unreleased]" heading');
  }
  let end = lines.length;
  for (let i = start + 1; i < lines.length; i++) {
    if (/^## /.test(lines[i]) || /^\[[^\]]+\]:\s/.test(lines[i])) { end = i; break; }
  }
  const notes = lines.slice(start + 1, end);
  while (notes.length && notes[0].trim() === '') notes.shift();
  while (notes.length && notes[notes.length - 1].trim() === '') notes.pop();
  if (notes.length === 0 && !allowEmpty) {
    throw new VersionError(
      'nothing is recorded under "## [Unreleased]". Add the notes first, or pass --allow-empty');
  }

  const section = [`## [${version}] - ${date}`];
  if (notes.length) section.push('', ...notes);
  const rest = lines.slice(end);
  const firstContent = rest.findIndex((line) => line.trim() !== '');
  const tail = firstContent === -1 ? [] : rest.slice(firstContent);
  const out = [...lines.slice(0, start + 1), '', ...section];
  if (tail.length) out.push('', ...tail);
  while (out.length && out[out.length - 1].trim() === '') out.pop();

  // Comparison links, when the file keeps them.
  const linkIndex = out.findIndex((line) => /^\[Unreleased\]:\s/.test(line));
  if (linkIndex !== -1) {
    const m = /^\[Unreleased\]:\s+(\S+?)\/compare\/v(\S+)\.\.\.HEAD\s*$/.exec(out[linkIndex]);
    if (m) {
      const base = m[1];
      out[linkIndex] = `[Unreleased]: ${base}/compare/v${version}...HEAD`;
      out.splice(linkIndex + 1, 0, `[${version}]: ${base}/compare/v${previous}...v${version}`);
    }
  }

  let result = out.join(eol);
  if (!result.endsWith(eol)) result += eol;
  return result;
}

// The notes recorded under "## [<version>]", without the heading: a
// release's notes. Null when there is no such heading.
export function changelogSection(text, version) {
  const lines = text.split(/\r?\n/);
  const start = lines.findIndex((line) => line === `## [${version}]` || line.startsWith(`## [${version}] `));
  if (start === -1) return null;
  let end = lines.length;
  for (let i = start + 1; i < lines.length; i++) {
    if (/^## /.test(lines[i]) || /^\[[^\]]+\]:\s/.test(lines[i])) { end = i; break; }
  }
  const notes = lines.slice(start + 1, end);
  while (notes.length && notes[0].trim() === '') notes.shift();
  while (notes.length && notes[notes.length - 1].trim() === '') notes.pop();
  return notes.join('\n');
}

// The newest version heading below "## [Unreleased]", or null.
export function newestChangelogVersion(text) {
  const m = /^## \[(?!Unreleased\])([^\]]+)\]/m.exec(text);
  return m ? m[1] : null;
}

export function todayIso(now = new Date()) {
  const pad = (n) => String(n).padStart(2, '0');
  return `${now.getFullYear()}-${pad(now.getMonth() + 1)}-${pad(now.getDate())}`;
}

export function readVersionFile(root) {
  const file = join(root, 'VERSION');
  if (!existsSync(file)) throw new VersionError(`${file} does not exist`);
  const raw = readFileSync(file, 'utf8');
  if (raw.charCodeAt(0) === 0xfeff) throw new VersionError('VERSION starts with a byte order mark');
  const body = raw.replace(/\r?\n$/, '');
  if (/[\r\n]/.test(body)) throw new VersionError('VERSION must hold exactly one line');
  if (body !== body.trim()) throw new VersionError('VERSION has spaces around the version');
  parseVersion(body);
  return body;
}

function writeAtomic(file, text) {
  const tmp = `${file}.tmp`;
  writeFileSync(tmp, text, 'utf8');
  renameSync(tmp, file);
}

function parseArgs(argv) {
  const opts = { root: null, date: null, dryRun: false, allowEmpty: false, positional: [] };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--root') opts.root = argv[++i];
    else if (a === '--date') opts.date = argv[++i];
    else if (a === '--dry-run') opts.dryRun = true;
    else if (a === '--allow-empty') opts.allowEmpty = true;
    else if (a === '-h' || a === '--help') opts.positional.unshift('help');
    else if (a.startsWith('--')) throw new VersionError(`unknown option ${a}`);
    else opts.positional.push(a);
  }
  return opts;
}

const HELP = `Usage: node tools/version.mjs <command>

  get                    Print the version in VERSION
  check                  Validate VERSION (exit 1 when it is invalid)
  derive                 Print the derived fields as JSON
  notes [<version>]      Print that version's CHANGELOG.md notes (default: VERSION's)
  bump c                 Fixes and internal changes   (alpha.0.0.0 -> alpha.0.0.1)
  bump b                 Compatible additions         (alpha.0.0.3 -> alpha.0.1.0)
  bump a                 Breaking changes             (alpha.0.4.2 -> alpha.1.0.0)
  bump stage beta|rc     Next stage                   (alpha.2.3.1 -> beta.0.0.0)
  bump release           Release an rc                (1.0.0-rc.0.1.0 -> 1.0.0)
  bump target <x.y.z>    Start the next target        (1.0.0 -> 1.1.0-alpha.0.0.0)

Options
  --root <dir>           Repository root (default: the one holding this script)
  --date <YYYY-MM-DD>    Date for the new CHANGELOG.md heading (default: today)
  --dry-run              Print the result and write nothing
  --allow-empty          Bump even when "## [Unreleased]" holds no notes
`;

export function main(argv, io = { out: console.log, err: console.error }) {
  let opts;
  try {
    opts = parseArgs(argv);
  } catch (e) {
    io.err(`version: ${e.message}`);
    return 2;
  }
  const root = resolve(opts.root ?? join(dirname(fileURLToPath(import.meta.url)), '..'));
  const [command, kind, arg] = opts.positional;

  try {
    switch (command) {
      case 'get':
        io.out(readVersionFile(root));
        return 0;
      case 'check': {
        const version = readVersionFile(root);
        io.out(`VERSION ok: ${version}`);
        return 0;
      }
      case 'derive':
        io.out(JSON.stringify(deriveFields(readVersionFile(root)), null, 2));
        return 0;
      case 'notes': {
        const version = kind ?? readVersionFile(root);
        parseVersion(version);
        const changelogFile = join(root, 'CHANGELOG.md');
        if (!existsSync(changelogFile)) throw new VersionError(`${changelogFile} does not exist`);
        const notes = changelogSection(readFileSync(changelogFile, 'utf8'), version);
        if (notes === null) throw new VersionError(`CHANGELOG.md has no "## [${version}]" heading`);
        if (!notes) throw new VersionError(`nothing is recorded under "## [${version}]"`);
        io.out(notes);
        return 0;
      }
      case 'bump': {
        if (!kind) throw new VersionError('bump needs c, b, a, stage, release or target');
        const current = readVersionFile(root);
        const next = bumpVersion(current, kind, arg);
        const date = opts.date ?? todayIso();
        if (!/^\d{4}-\d{2}-\d{2}$/.test(date)) throw new VersionError('--date takes YYYY-MM-DD');
        const changelogFile = join(root, 'CHANGELOG.md');
        if (!existsSync(changelogFile)) throw new VersionError(`${changelogFile} does not exist`);
        const changelog = rollChangelog(readFileSync(changelogFile, 'utf8'), current, next, date,
          { allowEmpty: opts.allowEmpty });
        if (opts.dryRun) {
          io.out(`${current} -> ${next} (dry run, nothing written)`);
          return 0;
        }
        writeAtomic(join(root, 'VERSION'), `${next}\n`);
        writeAtomic(changelogFile, changelog);
        io.out(`${current} -> ${next}`);
        return 0;
      }
      case 'help':
      case undefined:
        io.out(HELP);
        return command ? 0 : 2;
      default:
        throw new VersionError(`unknown command "${command}"`);
    }
  } catch (e) {
    if (e instanceof VersionError) {
      io.err(`version: ${e.message}`);
      return 1;
    }
    throw e;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
