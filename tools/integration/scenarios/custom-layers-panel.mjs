// window: layers
// The Custom Layers Panel, phase A, through the panel's debug port: with no
// document it says so; a document's layers come in their order, a layer
// opens to show its objects top first, and changes made by script (as the
// native panel's would be) show: the core sends each within 150 ms once
// Illustrator lets its walk run. (Illustrator notices a script's change
// during the script and finishes the script first, and when it sends the
// notice is its own: run in the background under a script call, it took up
// to a second or more. So the time from the change, and the wait, are
// recorded, not checked; the manual checklist times edits in the native
// panel.) Then the budgets of plan
// 9.4: 1,000 top-level layers load in under 150 ms, a 10,000-object layer
// opens to its first page in under 300 ms with Show more for the rest, and
// a draw while scrolling stays short. Documents come from the page's own
// evalScript and tools/integration/fixtures/make-large-doc.jsx. Switched
// off, the panel says so and offers its settings, and the core answers
// nothing of the tree; on again, the layers come back.

import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { PORTS, core, openRow, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const t = scenario('custom-layers-panel');
const repo = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const fixtures = join(repo, 'tools', 'integration', 'fixtures', 'make-large-doc.jsx').replace(/\\/g, '/');

const script = (body) => page(port, `
  return await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));`);
const names = () => page(port, 'return window.__iptLayers.rowNames();');
const message = () => page(port, `return document.getElementById('message').hidden ? '' : document.getElementById('message').textContent;`);
const until = async (test, ms = 10000) => {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    if (await test()) return true;
    await sleep(100);
  }
  return false;
};
// From a change by script to the panel showing it, in the page's clock.
const latency = (body, expected) => page(port, `
  const start = performance.now();
  await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));
  for (let i = 0; i < 400; i++) {
    if (window.__iptLayers.rowNames().includes(${JSON.stringify(expected)})) return performance.now() - start;
    await new Promise((resolve) => setTimeout(resolve, 5));
  }
  return null;`);
const closeAll = () => script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');

try {
  t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
  t.check('with no document, it says so', await until(async () => /No document is open/.test(await message())), await message());

  // A small document: Layer 1 at the bottom, then Background, then Art on top.
  await script(`var d = app.documents.add(DocumentColorSpace.RGB);
    d.layers.add().name = "Background"; var art = d.layers.add(); art.name = "Art";
    var logo = art.pathItems.rectangle(500, 100, 80, 80); logo.name = "Logo";
    var g = art.groupItems.add(); g.pathItems.ellipse(300, 100, 40, 40); g.pathItems.ellipse(300, 200, 40, 40);
    art.pathItems.rectangle(200, 100, 20, 20);
    d.layers.getByName("Background").printable = false; "made"`);
  t.check('a document\'s layers, top first', await until(async () => JSON.stringify(await names()) === '["Art","Background","Layer 1"]'),
    await names());
  const noprint = await page(port, `return [...document.querySelectorAll('#rows .row')].filter((r) => r.classList.contains('is-noprint')).map((r) => r.querySelector('.name').textContent);`);
  t.check('a non-printing layer is shown as one', JSON.stringify(noprint) === '["Background"]', noprint);
  const colors = await page(port, `return [...document.querySelectorAll('#rows .row .swatch')].length;`);
  t.check('each layer shows its color', colors === 3, colors);

  const opening = await openRow(port, 'Art', async () => (await names()).length === 6);
  t.check('Art opens', opening.opened, opening);
  t.attach('opening', opening);
  const opened = opening.opened;
  const rows = await names();
  t.check('to its objects, top first: the last made first', opened && rows[0] === 'Art' && rows[3] === 'Logo', rows);
  const kinds = await page(port, `return [...document.querySelectorAll('#rows .row')].map((r) => [...r.classList].filter((c) => !['row'].includes(c) && !c.startsWith('is-'))[0]);`);
  t.check('with an icon by kind', JSON.stringify(kinds.slice(0, 4)) === '["layer","path","group","path"]', kinds);

  // Changes made by script, as an edit in the native panel would be.
  const coreMs = async () => (await core(port, 'custom-layers-panel.state')).stats.lastDeltaMs;
  // Once Illustrator let the walk run: a change made by script is noticed
  // during the script, and the walk waits for it to finish (lastWaitMs).
  const oursMs = async () => {
    const s = (await core(port, 'custom-layers-panel.state')).stats;
    return s.lastDeltaMs - s.lastWaitMs;
  };
  const renamed = await latency('app.activeDocument.layers.getByName("Background").name = "Paper"; "done"', 'Paper');
  const renamedCore = await coreMs();
  t.attach('renameMs', { fromChange: renamed, fromNotice: renamedCore,
    core: (await core(port, 'custom-layers-panel.state')).stats, notices: (await core(port, 'custom-layers-panel.state')).notices,
    soon: (await core(port, 'test.state')).soon });
  // A layer's rename kept Illustrator's main thread busy for a second or
  // two around its notice in these runs (in the background, under a
  // script), and the walk waits its turn on that thread: recorded only.
  t.check('a renamed layer shows', renamed !== null, { renamed, renamedCore });
  const added = await latency('app.activeDocument.layers.getByName("Art").pathItems.rectangle(100, 300, 10, 10).name = "Dot"; "done"', 'Dot');
  const addedCore = await coreMs();
  const addedOurs = await oursMs();
  t.attach('addMs', { fromChange: added, fromNotice: addedCore, ours: addedOurs });
  t.check('a new object in an open layer shows, sent within 150 ms once Illustrator lets it', added !== null && addedOurs < 150,
    { added, addedCore, addedOurs });
  const newLayer = await latency('app.activeDocument.layers.add().name = "Top"; "done"', 'Top');
  const newLayerCore = await coreMs();
  const newLayerOurs = await oursMs();
  t.attach('newLayerMs', { fromChange: newLayer, fromNotice: newLayerCore, ours: newLayerOurs });
  t.check('a new layer shows, sent within 150 ms once Illustrator lets it', newLayer !== null && newLayerOurs < 150,
    { newLayer, newLayerCore, newLayerOurs });
  await script('app.activeDocument.layers.getByName("Paper").visible = false; "hidden"');
  t.check('a hidden layer is shown as hidden', await until(async () => await page(port, `return !![...document.querySelectorAll('#rows .row.is-hidden .name')].find((n) => n.textContent === 'Paper');`)), await names());
  const state = await core(port, 'custom-layers-panel.state');
  t.attach('coreState', state.stats);
  t.check('those came as deltas, not reloads', state.stats.deltas >= 3, state.stats);

  // Budgets: 1,000 top-level layers (budget: first load under 150 ms).
  await script(`$.evalFile(new File(${JSON.stringify(fixtures)})); iptFixtures.layers(1000)`);
  t.check('1,000 layers load', await until(async () => (await names()).length === 1000, 60000), (await names()).length);
  // As when the panel opens on a document already there: loaded again once
  // Illustrator has settled, three times.
  await sleep(1500);
  const loads = [];
  for (let i = 0; i < 3; i++) {
    await page(port, 'await window.__iptLayers.reload(); return true;');
    loads.push(await page(port, 'return window.__iptLayers.loadMs;'));
  }
  loads.sort((a, b) => a - b);
  t.attach('loadMs1000', loads);
  t.check('in under 150 ms', loads[1] < 150, loads);
  const scroll1000 = await page(port, 'return window.__iptLayers.measureDraw(100, 7);');
  t.attach('draw1000', scroll1000);
  t.check('and each draw while scrolling fits in a frame', scroll1000.max < 16 && scroll1000.median < 4, scroll1000);
  await script('app.activeDocument.close(SaveOptions.DONOTSAVECHANGES); "closed"'); // the small one stays open behind

  // A 10,000-object layer (budget: first page under 300 ms).
  await script(`$.evalFile(new File(${JSON.stringify(fixtures)})); iptFixtures.objects(10000)`);
  t.check('a 10,000-object document loads', await until(async () => JSON.stringify(await names()) === '["Objects"]', 120000), await names());
  const firstPage = (await openRow(port, 'Objects', async () => (await names()).length === 502, { timeoutMs: 30000 })).opened;
  t.check('its layer opens', firstPage, await names());
  const big = await names();
  t.check('to a first page of 500, with Show more for the rest', firstPage && big[501] === 'Show more 500/10000', big.slice(-2));
  const expand = await page(port, 'return window.__iptLayers.expandMs;');
  t.attach('expandMs10000', expand);
  t.check('in under 300 ms', expand !== null && expand < 300, expand);
  const scroll10000 = await page(port, 'return window.__iptLayers.measureDraw(100, 7);');
  t.attach('draw10000', scroll10000);
  t.check('each draw while scrolling it fits in a frame', scroll10000.max < 16 && scroll10000.median < 4, scroll10000);
  // Only the rows in view are drawn: to the end first, where Show more is.
  await page(port, `
    const scroller = document.getElementById('scroller');
    scroller.scrollTop = scroller.scrollHeight;
    for (let i = 0; i < 3; i++) await new Promise((resolve) => requestAnimationFrame(resolve));
    [...document.querySelectorAll('#rows .row.more')].forEach((r) => r.click());
    return true;`);
  const more = await until(async () => {
    const n = await names();
    return n.length >= 1002 || n.includes('Show more 1000/10000');
  });
  t.check('Show more brings the next page', more, (await names()).slice(-2));

  // Off: the panel says so, with a way to its settings; on again, it loads.
  await core(port, 'core.setEnabled', { module: 'custom-layers-panel', enabled: false });
  t.check('switched off, the panel says so', await until(async () => /is off/.test(await message())), await message());
  const button = await page(port, `return [...document.querySelectorAll('#message button')].map((b) => b.textContent);`);
  t.check('and offers its settings', button.includes('Open its settings'), button);
  let refused = null;
  try {
    await core(port, 'custom-layers-panel.state');
  } catch (error) {
    refused = String(error && error.message ? error.message : error); // the code stays in the page
  }
  t.check('and the core answers nothing of the tree', /switched off/.test(refused), refused);
  await core(port, 'core.setEnabled', { module: 'custom-layers-panel', enabled: true });
  t.check('on again, the layers come back', await until(async () => (await message()) === '' && (await names()).length > 0, 15000),
    { message: await message(), rows: (await names()).length });
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    await closeAll();
  } catch {
    // the runner closes what is left before it quits
  }
}
