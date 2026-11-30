#!/usr/bin/env node
// Packages a release build for one system into dist/: the zip a person
// installs from (the plug-in, the signed CEP extension, the scripts that
// install and remove them, INSTALL.txt and LICENSE), and the installer when
// its tool is there (Inno Setup on Windows; on macOS,
// installer/macos/build-pkg.sh).
//
//   node tools/package.mjs                    this system, from the release preset's build
//   node tools/package.mjs --build build/win-x64/Release
//   node tools/package.mjs --no-installer     the zip only
//   node tools/package.mjs --unsigned         no ZXPSignCmd: an extension only CEP's debug mode loads
//
// The CEP extension is signed with ZXPSignCmd (Adobe's CEP resources), found
// on PATH, in IPT_ZXPSIGNCMD, or in ~/Tools/ZXPSignCmd. With IPT_ZXP_CERT and
// IPT_ZXP_PASSWORD it signs with that certificate; otherwise with a
// self-signed one made for this run and deleted after it, which CEP accepts
// (alpha builds). IPT_ZXP_TSA names a timestamp server; without one nothing is
// sent anywhere. Inno Setup's ISCC is found on PATH, in IPT_ISCC, or where its
// installer puts it.

import { execFileSync } from 'node:child_process';
import { randomBytes } from 'node:crypto';
import { cpSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { homedir, tmpdir } from 'node:os';
import { delimiter, dirname, join, relative, resolve, sep } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

import { BUNDLE_ID, main as genManifest } from './gen-manifest.mjs';
import { deriveFields, readVersionFile } from './version.mjs';

export const PRODUCT = 'illustrator-powertoys';

// scripts: copied from installer/<installer>/ to the top of the zip.
export const PLATFORMS = {
  windows: { build: join('build', 'win-x64', 'Release'), label: 'windows-x64', installer: 'windows',
    scripts: ['install.cmd', 'install.ps1', 'uninstall.cmd'] },
  macos: { build: join('build', 'mac-universal', 'Release'), label: 'macos-universal', installer: 'macos',
    scripts: ['install.sh', 'uninstall.sh'] },
};

// What of ui/ is development only: debug ports, the manifest's template and
// its development copy (the bundle gets its own), Node's package file for
// the UI tests, the spike probes' pages, and an older signature (META-INF
// and mimetype), left when a signed copy was put over the development link.
export function bundled(path) {
  const p = path.split(sep).join('/');
  return !(p === '.debug' || p === 'package.json' || p === 'spikes' || p.startsWith('spikes/') ||
    p === 'CSXS/manifest.template.xml' || p === 'CSXS/manifest.xml' || /(^|\/)\.DS_Store$/.test(p) ||
    p === 'META-INF' || p.startsWith('META-INF/') || p === 'mimetype');
}

export function names(version, platform) {
  const label = PLATFORMS[platform].label;
  return {
    folder: PRODUCT,
    zip: `${PRODUCT}-${version}-${label}.zip`,
    setup: `${PRODUCT}-${version}-${label}-setup`,
    pkg: `${PRODUCT}-${version}-${label}.pkg`,
  };
}

// INSTALL.txt from its template: {{version}} is the only placeholder.
export function fillTemplate(text, fields) {
  return text.replace(/\{\{(\w+)\}\}/g, (all, key) => {
    if (!(key in fields)) throw new Error(`INSTALL.txt template: unknown placeholder ${all}`);
    return fields[key];
  });
}

function onPath(names) {
  for (const dir of (process.env.PATH || '').split(delimiter)) {
    for (const name of names) {
      const file = join(dir, name);
      if (dir && existsSync(file)) return file;
    }
  }
  return null;
}

function findZxpSign() {
  if (process.env.IPT_ZXPSIGNCMD) return process.env.IPT_ZXPSIGNCMD;
  const exe = process.platform === 'win32' ? 'ZXPSignCmd.exe' : 'ZXPSignCmd';
  return onPath([exe]) ?? [join(homedir(), 'Tools', 'ZXPSignCmd', exe)].find((f) => existsSync(f)) ?? null;
}

function findIscc() {
  if (process.env.IPT_ISCC) return process.env.IPT_ISCC;
  const places = [process.env['ProgramFiles(x86)'], process.env.ProgramFiles, process.env.LOCALAPPDATA && join(process.env.LOCALAPPDATA, 'Programs')]
    .filter(Boolean).map((base) => join(base, 'Inno Setup 6', 'ISCC.exe'));
  return onPath(['ISCC.exe', 'iscc']) ?? places.find((f) => existsSync(f)) ?? null;
}

// Windows' own tar (bsdtar) reads and writes zips; a GNU tar earlier on
// PATH, as Git's is, takes C: for a remote host.
const TAR = process.platform === 'win32' ? join(process.env.SystemRoot || 'C:\Windows', 'System32', 'tar.exe') : 'tar';

function run(file, args, options = {}) {
  return execFileSync(file, args, { stdio: ['ignore', 'pipe', 'pipe'], encoding: 'utf8', ...options });
}

// Signs the staged extension folder in place: ZXPSignCmd writes a .zxp (a
// zip with META-INF/signatures.xml), which is unpacked over the folder.
function signExtension(zxpSign, folder, work, io) {
  let cert = process.env.IPT_ZXP_CERT;
  let password = process.env.IPT_ZXP_PASSWORD;
  if (cert && !password) throw new Error('IPT_ZXP_CERT is set but IPT_ZXP_PASSWORD is not');
  if (!cert) {
    cert = join(work, 'self-signed.p12');
    password = randomBytes(18).toString('base64url');
    run(zxpSign, ['-selfSignedCert', 'US', 'NA', 'illustrator-powertoys contributors', 'Illustrator PowerToys (self-signed)',
      password, cert, '-validityDays', '3650']);
    io.out('Signing with a self-signed certificate made for this run');
  }
  const zxp = join(work, `${BUNDLE_ID}.zxp`);
  const args = ['-sign', folder, zxp, cert, password];
  if (process.env.IPT_ZXP_TSA) args.push('-tsa', process.env.IPT_ZXP_TSA);
  run(zxpSign, args);
  run(zxpSign, ['-verify', zxp]);
  rmSync(folder, { recursive: true, force: true });
  mkdirSync(folder, { recursive: true });
  run(TAR, ['-xf', zxp, '-C', folder]);
  run(zxpSign, ['-verify', folder]);
}

export function packageBuild({ root, platform, build, installer = true, unsigned = false, io = { out: console.log, err: console.error } }) {
  const version = readVersionFile(root);
  const fields = deriveFields(version);
  const n = names(version, platform);
  const dist = join(root, 'dist');
  const stage = join(dist, 'stage', platform);
  const top = join(stage, n.folder);
  rmSync(stage, { recursive: true, force: true });
  mkdirSync(top, { recursive: true });

  // The plug-in: a file on Windows, a bundle on macOS.
  const plugin = join(build, 'IllustratorPowerToys.aip');
  if (!existsSync(plugin)) throw new Error(`no plug-in at ${plugin}: build the release preset first`);
  const pluginDir = join(top, 'Plug-ins', PRODUCT);
  mkdirSync(pluginDir, { recursive: true });
  cpSync(plugin, join(pluginDir, 'IllustratorPowerToys.aip'), { recursive: true });

  // The CEP extension: ui/ without its development files, and its manifest.
  const cep = join(top, 'CEP', BUNDLE_ID);
  const ui = join(root, 'ui');
  cpSync(ui, cep, { recursive: true, filter: (src) => src === ui || bundled(relative(ui, src)) });
  const quiet = { out: () => {}, err: (s) => io.err(s) };
  if (genManifest(['--root', root, '--out', cep], quiet) !== 0) throw new Error('the CEP manifest could not be written');

  if (unsigned) {
    io.out('The CEP extension is not signed: only a CEP in debug mode loads it');
  } else {
    const zxpSign = findZxpSign();
    if (!zxpSign) throw new Error('ZXPSignCmd was not found (PATH, IPT_ZXPSIGNCMD or ~/Tools/ZXPSignCmd); pass --unsigned to skip signing');
    const work = mkdtempSync(join(tmpdir(), 'ipt-sign-'));
    try {
      signExtension(zxpSign, cep, work, io);
    } finally {
      rmSync(work, { recursive: true, force: true }); // the self-signed certificate goes with it
    }
  }

  // INSTALL.txt, the license, and the scripts that install and remove it.
  const dir = join(root, 'installer', PLATFORMS[platform].installer);
  writeFileSync(join(top, 'INSTALL.txt'), fillTemplate(readFileSync(join(dir, 'INSTALL.txt'), 'utf8'), { version: fields.full }));
  cpSync(join(root, 'LICENSE'), join(top, 'LICENSE.txt'));
  for (const script of PLATFORMS[platform].scripts) cpSync(join(dir, script), join(top, script));

  const zip = join(dist, n.zip);
  rmSync(zip, { force: true });
  run(TAR, ['-a', '-c', '-f', zip, '-C', stage, n.folder]);
  io.out(`Wrote ${zip}`);
  const written = [zip];

  if (installer && platform === 'windows') {
    const iscc = findIscc();
    if (!iscc) {
      io.out('Inno Setup 6 was not found (PATH, IPT_ISCC or its install folder): no installer this time');
    } else {
      run(iscc, ['/Q', `/DAppVersion=${fields.full}`, `/DNumericVersion=${fields.numeric4}`, `/DStageDir=${top}`,
        `/DOutputDir=${dist}`, `/DOutputName=${n.setup}`, join(dir, 'illustrator-powertoys.iss')]);
      written.push(join(dist, `${n.setup}.exe`));
      io.out(`Wrote ${written[written.length - 1]}`);
    }
  } else if (installer && platform === 'macos') {
    if (process.platform !== 'darwin') {
      io.out('The macOS package is built on a Mac: no installer this time');
    } else {
      run('bash', [join(dir, 'build-pkg.sh'), top, fields.full, join(dist, n.pkg)], { stdio: 'inherit' });
      written.push(join(dist, n.pkg));
    }
  }
  return { version, stage: top, written };
}

export function main(argv, io = { out: console.log, err: console.error }) {
  const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
  let platform = process.platform === 'darwin' ? 'macos' : 'windows';
  let build = null;
  let installer = true;
  let unsigned = false;
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--platform') platform = argv[++i];
    else if (a === '--build') build = resolve(argv[++i]);
    else if (a === '--no-installer') installer = false;
    else if (a === '--unsigned') unsigned = true;
    else {
      io.err(`package: unknown argument ${a}`);
      return 2;
    }
  }
  if (!PLATFORMS[platform]) {
    io.err(`package: --platform takes ${Object.keys(PLATFORMS).join(' or ')}`);
    return 2;
  }
  try {
    packageBuild({ root, platform, build: build ?? join(root, PLATFORMS[platform].build), installer, unsigned, io });
    return 0;
  } catch (error) {
    io.err(`package: ${error.stderr ? `${error.message}\n${error.stderr}` : error.message}`);
    return 1;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main(process.argv.slice(2));
}
