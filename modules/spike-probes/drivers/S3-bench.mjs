#!/usr/bin/env node
// Spike S3: the bridge bench, run in the open settings window through its
// remote debugging port. S3-bench.ps1 starts Illustrator, opens the window,
// and runs this; it writes build/spikes/S3-bench.json.
//
//   node modules/spike-probes/drivers/S3-bench.mjs [--port 8701] [--phase main|after-close] [--quick]

import { writeFileSync, mkdirSync, existsSync, readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { evaluate } from '../../../tools/integration/cdp.mjs';

const here = dirname(fileURLToPath(import.meta.url));
const outFile = resolve(here, '../../../build/spikes/S3-bench.json');

const sleep = (ms) => new Promise((ok) => setTimeout(ok, ms));
const KB = 1024;
const MB = 1024 * 1024;

async function inPage(port, code, timeoutMs = 600000) {
  return evaluate(port, `import("../spikes/bench.js").then(async (bench) => { ${code} })`, { timeoutMs });
}

async function waitForPage(port, timeoutMs = 60000) {
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    try {
      const ready = await evaluate(port, 'document.readyState === "complete" && !/Connecting/.test(document.body.innerText)', { timeoutMs: 3000 });
      if (ready) return true;
    } catch {
      // not up yet
    }
    await sleep(500);
  }
  return false;
}

async function main(argv) {
  let port = 8701;
  let phase = 'main';
  let quick = false;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--port') port = Number(argv[++i]);
    else if (argv[i] === '--phase') phase = argv[++i];
    else if (argv[i] === '--quick') quick = true;
  }
  const report = existsSync(outFile) && phase !== 'main' ? JSON.parse(readFileSync(outFile, 'utf8')) : { phases: {} };
  const step = async (name, fn) => {
    const started = Date.now();
    process.stdout.write(`S3: ${name} ...`);
    try {
      report.phases[name] = { ok: true, result: await fn() };
    } catch (error) {
      report.phases[name] = { ok: false, error: error.message };
    }
    report.phases[name].seconds = (Date.now() - started) / 1000;
    console.log(report.phases[name].ok ? ' done' : ` failed: ${report.phases[name].error}`);
    mkdirSync(dirname(outFile), { recursive: true });
    writeFileSync(outFile, JSON.stringify(report, null, 2) + '\n');
  };
  const n = (full, small) => (quick ? small : full);

  if (!(await waitForPage(port))) {
    console.error('S3: the settings window did not come up.');
    return 2;
  }

  if (phase === 'main') {
    await step('csxs sequential', () => inPage(port, `return bench.run({ transport: "csxs",
      sizes: [${KB}, ${64 * KB}, ${MB}, 3600000],
      counts: { ${KB}: ${n(1000, 50)}, ${64 * KB}: ${n(1000, 50)}, ${MB}: ${n(200, 5)}, 3600000: ${n(30, 2)} } });`));
    await step('csxs over the limit', () => inPage(port, `return bench.run({ transport: "csxs", sizes: [${4 * MB}], count: 1 });`));
    await step('csxs concurrent', () => inPage(port, `return {
      small: await bench.run({ transport: "csxs", concurrent: 100, concurrentBytes: ${KB} }),
      medium: await bench.run({ transport: "csxs", concurrent: 100, concurrentBytes: ${64 * KB} }) };`));
    await step('second extension open', () => inPage(port, `
      await bench.request("core.openWindow", { window: "spike-palette-modeless" });
      await new Promise((ok) => setTimeout(ok, 4000));
      return {
        sequential: await bench.run({ transport: "csxs", sizes: [${KB}, ${64 * KB}], count: ${n(1000, 50)} }),
        concurrent: await bench.run({ transport: "csxs", concurrent: 100, concurrentBytes: ${KB} }) };`));
    await step('script sequential', () => inPage(port, `return bench.run({ transport: "script",
      sizes: [${KB}, ${64 * KB}, ${MB}], counts: { ${KB}: ${n(200, 20)}, ${64 * KB}: ${n(200, 20)}, ${MB}: ${n(20, 2)} } });`));
    await step('script concurrent', () => inPage(port, `return bench.run({ transport: "script", concurrent: 50, concurrentBytes: ${KB} });`));
    await step('reload during a burst', async () => {
      await inPage(port, `bench.burst(200, ${64 * KB}); setTimeout(() => location.reload(), 30); return true;`, 10000).catch(() => {});
      await sleep(3000);
      const back = await waitForPage(port, 30000);
      const after = back ? await inPage(port, `return bench.run({ transport: "csxs", sizes: [${KB}], count: 50 });`) : null;
      return { pageCameBack: back, after };
    });
    // Last: closes the window in the middle of a burst. S3-bench.ps1 then
    // checks the core over the script transport and reopens the window.
    await step('close during a burst', async () => {
      await inPage(port, `bench.burst(200, ${64 * KB}); setTimeout(() => window.__adobe_cep__.closeExtension(), 30); return true;`, 10000).catch(() => {});
      return { closed: true };
    });
  } else if (phase === 'after-close') {
    await step('after reopening', () => inPage(port, `return bench.run({ transport: "csxs", sizes: [${KB}, ${64 * KB}], count: 100 });`));
  }
  return 0;
}

process.exitCode = await main(process.argv.slice(2));
