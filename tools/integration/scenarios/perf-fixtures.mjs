// window: layers
// The budgets' large fixtures, which take minutes to make, so only with
// IPT_PERF=1: 50,000 and 100,000 objects in sublayers of 1,000 under one
// layer. For each, through the Custom Layers Panel: the first load, a
// sublayer opened to its first page, a draw while scrolling, a change and
// a selection of a whole sublayer sent once Illustrator lets the walk run,
// and the largest page against the bridge's 4 MB ceiling (spike S3). The
// change and the selection are made by script, and Illustrator finishes the
// script before the walk can run: that wait (lastWaitMs) is recorded, not
// counted.

import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { PORTS, core, evaluate, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const t = scenario('perf-fixtures');
const repo = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const fixtures = join(repo, 'tools', 'integration', 'fixtures', 'make-large-doc.jsx').replace(/\\/g, '/');

const script = (body) => page(port, `
  return await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));`);
// Making a fixture takes minutes: its own, longer timeout.
const slow = (body) => evaluate(port, `(async () => await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve)))()`,
  { timeoutMs: 900000 });
const names = () => page(port, 'return window.__iptLayers.rowNames();');
const until = async (test, ms = 10000) => {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    if (await test()) return true;
    await sleep(200);
  }
  return false;
};
const open = (name) => page(port, `
  const row = [...document.querySelectorAll('#rows .row')].find((r) => r.querySelector('.name')?.textContent === ${JSON.stringify(name)});
  if (!row) return false;
  row.querySelector('.caret').click();
  return true;`);

async function fixture(count) {
  const label = `${count / 1000},000 objects`;
  const started = Date.now();
  await slow(`$.evalFile(new File(${JSON.stringify(fixtures)})); iptFixtures.nested(${count})`);
  const madeMs = Date.now() - started;
  const loaded = await until(async () => JSON.stringify(await names()) === '["Nested"]', 180000);
  t.check(`${label}: the document loads`, loaded, await names());
  await sleep(2000);
  const loads = [];
  for (let i = 0; i < 3; i++) {
    await page(port, 'await window.__iptLayers.reload(); return true;');
    loads.push(await page(port, 'return window.__iptLayers.loadMs;'));
  }
  loads.sort((a, b) => a - b);
  t.check(`${label}: first load under 150 ms`, loads[1] < 150, loads);

  await open('Nested');
  const parts = count / 1000;
  const part = `Part ${parts}`; // the last made, so the top one
  await until(async () => (await names()).length === parts + 1, 30000);
  await open(part);
  const first = await until(async () => (await names()).includes('Show more 500/1000'), 30000);
  const expandMs = await page(port, 'return window.__iptLayers.expandMs;');
  t.check(`${label}: a sublayer's first page under 300 ms`, first && expandMs < 300, { first, expandMs });
  const draw = await page(port, 'return window.__iptLayers.measureDraw(100, 7);');
  t.check(`${label}: each draw while scrolling fits in a frame`, draw.max < 16, draw);

  // The largest page there is: a sublayer's 500 rows, under the ceiling.
  const nested = (await core(port, 'custom-layers-panel.state')).expanded || [];
  const size = await page(port, `
    const { createClient } = await import('../shared/bridge/client.js');
    const { createCsxsTransport } = await import('../shared/bridge/transport-csxs.js');
    const { createScriptTransport } = await import('../shared/bridge/transport-script.js');
    const client = createClient({ transport: createCsxsTransport(window.__adobe_cep__), bulkTransport: createScriptTransport(window.__adobe_cep__), client: 'integration-ui' });
    try {
      const hello = await client.request('core.hello', {});
      client.setBulk(hello.bulk);
      const id = ${JSON.stringify(nested.map((e) => e.id))}.slice(-1)[0];
      const page = await client.request('custom-layers-panel.children', { id, offset: 0 });
      return JSON.stringify(page).length;
    } finally {
      client.close();
    }`);
  t.check(`${label}: a page stays far under the 4 MB ceiling`, size > 0 && size < 4 * 1024 * 1024, size);

  // A change in an open sublayer, sent after Illustrator's notice.
  await script(`app.activeDocument.layers[0].layers.getByName("${part}").pathItems.rectangle(50, 50, 10, 10).name = "Late"; "added"`);
  const shown = await until(async () => (await names()).includes('Late'), 20000);
  const state = await core(port, 'custom-layers-panel.state');
  const ours = state.stats.lastDeltaMs - state.stats.lastWaitMs;
  t.check(`${label}: a change is sent within 150 ms once Illustrator lets it run`, shown && ours < 150, { ours, ...state.stats });

  // A whole sublayer selected by script: its rows marked.
  await script(`var d = app.activeDocument; d.selection = null; d.layers[0].layers.getByName("${part}").hasSelectedArtwork = true; "picked"`);
  const marked = await until(async () => ((await page(port, 'return window.__iptLayers.lastSelection;')) || {}).count >= 500, 20000);
  const sel = await core(port, 'custom-layers-panel.state');
  const oursSel = sel.stats.lastSelectionMs - sel.stats.lastWaitMs;
  t.check(`${label}: a sublayer's selection is sent within 100 ms once Illustrator lets it run`, marked && oursSel < 100,
    { oursSel, ...sel.stats });
  t.attach(`n${count}`, { madeMs, loads, expandMs, draw, pageBytes: size, walk: state.stats.lastWalkMs, delta: state.stats.lastDeltaMs,
    deltaWait: state.stats.lastWaitMs, selection: sel.stats.lastSelectionMs, selectionWait: sel.stats.lastWaitMs,
    selectionRead: sel.stats.lastSelectionReadMs, loadRetries: await page(port, 'return window.__iptLayers.loadRetries;') });
}

if (process.env.IPT_PERF !== '1') {
  t.skip('the large fixtures take minutes to make: set IPT_PERF=1 to run them');
} else {
  try {
    t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
    await script('app.documents.add(DocumentColorSpace.RGB); "held"'); // stays open behind each fixture
    await fixture(50000);
    await script('app.activeDocument.close(SaveOptions.DONOTSAVECHANGES); "closed"');
    await fixture(100000);
    t.finish();
  } catch (error) {
    t.fail(error);
  } finally {
    try {
      await script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
    } catch {
      // the runner closes what is left before it quits
    }
  }
}
