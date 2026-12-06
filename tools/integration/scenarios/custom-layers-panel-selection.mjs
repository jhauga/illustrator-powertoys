// window: layers
// The Custom Layers Panel, phase C, through the panel's debug port: a click
// on a row selects its objects, Ctrl-click adds or takes one away, Shift-
// click takes a range, and a layer's row selects what is on it and makes it
// the current layer. None of it is an undo step. Hidden or locked rows
// cannot be selected, and the selection stays. A selection made by script
// marks its rows, and their layer as holding it, and scrolls the first
// into view. Then the budget both ways with 1,000 selected objects,
// and the setting that turns it off.

import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { PORTS, openRow, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const t = scenario('custom-layers-panel-selection');
const repo = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const fixtures = join(repo, 'tools', 'integration', 'fixtures', 'make-large-doc.jsx').replace(/\\/g, '/');

const script = (body) => page(port, `
  return await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));`);
const ask = (method, params = {}) => page(port, `
  const { createClient } = await import('../shared/bridge/client.js');
  const { createCsxsTransport } = await import('../shared/bridge/transport-csxs.js');
  const client = createClient({ transport: createCsxsTransport(window.__adobe_cep__), client: 'integration-ui' });
  try {
    return await client.request(${JSON.stringify(method)}, ${JSON.stringify(params)});
  } catch (error) {
    return { error: error.code || String(error), message: error.message };
  } finally {
    client.close();
  }`);
const until = async (test, ms = 8000) => {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    if (await test()) return true;
    await sleep(100);
  }
  return false;
};
const names = () => page(port, 'return window.__iptLayers.rowNames();');
const rowJs = (name) =>
  `[...document.querySelectorAll('#rows .row')].find((r) => r.querySelector('.name')?.textContent === ${JSON.stringify(name)})`;
const click = (name, keys = {}) => page(port, `
  const row = ${rowJs(name)};
  if (!row) return false;
  row.querySelector('.name').dispatchEvent(new MouseEvent('click', { bubbles: true, ...${JSON.stringify(keys)} }));
  return true;`);
// The panel's marks, by row name: "Art:partial", "Logo:selected", "Art:current".
const marks = () => page(port, `
  return [...document.querySelectorAll('#rows .row')].flatMap((r) => {
    const name = r.querySelector('.name')?.textContent;
    const out = [];
    if (r.classList.contains('is-selected')) out.push(name + ':selected');
    if (r.classList.contains('is-partial')) out.push(name + ':partial');
    if (r.classList.contains('is-current')) out.push(name + ':current');
    return out;
  }).sort();`);
const has = async (wanted) => {
  const now = await marks();
  return wanted.every((m) => now.includes(m)) && now.filter((m) => !m.endsWith(':current')).length ===
    wanted.filter((m) => !m.endsWith(':current')).length;
};
// What Illustrator has selected, by name, and its current layer.
const selected = () => script(`var d = app.activeDocument, s = d.selection, o = [];
  for (var i = 0; i < s.length; i++) o.push(s[i].name || "-");
  o.sort().join(",") + "@" + d.activeLayer.name`);
const past = async () => {
  const s = await ask('custom-layers-panel.state');
  return s && s.undo ? s.undo.past : null;
};
const trail = [];
const mark = async (step) => trail.push(`${step}:${await past()}`);
const lastSelection = () => page(port, 'return window.__iptLayers.lastSelection;');
const note = () => page(port, `const n = document.getElementById('note'); return n.hidden ? '' : n.textContent;`);

let syncOff = false;
try {
  t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
  await script(`var d = app.documents.add(DocumentColorSpace.RGB); d.layers[0].name = "Base";
    d.layers[0].pathItems.rectangle(700, 50, 300, 300).name = "Paper";
    var art = d.layers.add(); art.name = "Art";
    art.pathItems.rectangle(500, 100, 80, 80).name = "Logo";
    art.pathItems.ellipse(300, 100, 40, 40).name = "Dot";
    var g = art.groupItems.add(); g.name = "Pair"; g.pathItems.ellipse(200, 300, 30, 30); g.pathItems.ellipse(200, 350, 30, 30);
    var notes = d.layers.add(); notes.name = "Notes"; notes.pathItems.rectangle(600, 400, 20, 20).name = "Hint";
    notes.locked = true; d.selection = null; d.activeLayer = d.layers.getByName("Base"); "made"`);
  t.check('the document\'s layers show', await until(async () => JSON.stringify(await names()) === '["Notes","Art","Base"]', 15000),
    await names());
  const opening = await openRow(port, 'Art', async () => (await names()).length === 6);
  t.check('Art opens to its objects, top first', JSON.stringify(await names()) === '["Notes","Art","Pair","Dot","Logo","Base"]',
    { names: await names(), ...opening });
  t.attach('opening', opening);
  await sleep(500);
  const steps = await past();
  await mark('start');

  // Panel to canvas.
  // The count is read at once: Illustrator settles a selection in the next
  // context, and a request's context must not make that an undo step.
  await click('Logo');
  await mark('logo');
  t.check('a click selects the row\'s object, and makes its layer current', await until(async () => (await selected()) === 'Logo@Art'),
    await selected());
  t.check('the row shows it, and its layer as holding it', await until(() => has(['Logo:selected', 'Art:partial', 'Art:current'])),
    await marks());
  await click('Dot', { ctrlKey: true });
  await sleep(300);
  await mark('ctrl dot');
  t.check('Ctrl-click adds one', await until(async () => (await selected()) === 'Dot,Logo@Art'), await selected());
  await click('Logo', { ctrlKey: true });
  await sleep(300);
  await mark('ctrl logo');
  t.check('and takes one away', await until(async () => (await selected()) === 'Dot@Art'), await selected());
  await click('Pair');
  await sleep(300);
  await mark('pair');
  t.check('a click on a group selects it whole', await until(async () => (await selected()) === 'Pair@Art'), await selected());
  await click('Logo', { shiftKey: true });
  await sleep(300);
  await mark('shift logo');
  t.check('Shift-click takes the range', await until(async () => (await selected()) === 'Dot,Logo,Pair@Art'), await selected());
  // All of Art is selected now: Illustrator may call the layer selected
  // whole, or holding a selection.
  t.check('marked in the panel', await until(async () => {
    const m = await marks();
    return ['Pair:selected', 'Dot:selected', 'Logo:selected'].every((x) => m.includes(x)) &&
      (m.includes('Art:selected') || m.includes('Art:partial'));
  }), await marks());
  await click('Base');
  await sleep(300);
  await mark('base');
  t.check('a layer\'s row selects what is on it, and makes it current', await until(async () => (await selected()) === 'Paper@Base'),
    await selected());
  t.check('and that layer is marked, the other no longer', await until(async () => {
    const m = await marks();
    return (m.includes('Base:selected') || m.includes('Base:partial')) && !m.some((x) => x.startsWith('Art:') && !x.endsWith(':current'));
  }), await marks());
  t.attach('baseMarks', await marks());
  await mark('end');
  t.attach('undoTrail', trail);
  t.check('none of it is an undo step', (await past()) === steps, { steps, now: await past(), trail });

  await click('Notes');
  await sleep(600);
  t.check('a locked layer cannot be selected, and the selection stays', (await selected()) === 'Paper@Notes' ||
    (await selected()) === 'Paper@Base', await selected());
  t.check('with a note why', /hidden or locked/.test(await note()), await note());

  // Canvas to panel.
  await script('var d = app.activeDocument; d.selection = null; d.layers.getByName("Art").pathItems.getByName("Dot").selected = true; "picked"');
  t.check('a selection by script marks its row and its layer', await until(() => has(['Dot:selected', 'Art:partial'])), await marks());
  const fromCanvas = await lastSelection();
  t.check('sent as the document\'s', fromCanvas && fromCanvas.cause === 'document', fromCanvas);
  await script('app.activeDocument.selection = null; "cleared"');
  t.check('and a cleared one clears them', await until(async () => (await marks()).every((m) => m.endsWith(':current'))), await marks());

  // A layer's row selects all of it, sublayers too; after that, a click on
  // one object leaves the sublayers unmarked (Illustrator's own word for
  // them stayed set, and marked them all).
  await script(`var art = app.activeDocument.layers.getByName("Art");
    var a = art.layers.add(); a.name = "SubA"; a.pathItems.rectangle(450, 300, 20, 20).name = "InA";
    var b = art.layers.add(); b.name = "SubB"; b.pathItems.rectangle(420, 330, 20, 20).name = "InB"; "subs"`);
  t.check('two sublayers show in Art', await until(async () => {
    const now = await names();
    return now.includes('SubA') && now.includes('SubB');
  }), await names());
  await click('Art');
  t.check('a layer\'s row selects its sublayers\' art too', await until(() => has(['Art:selected', 'SubA:selected', 'SubB:selected',
    'Pair:selected', 'Dot:selected', 'Logo:selected'])), await marks());
  await click('Dot');
  t.check('then a click on one object leaves the sublayers unmarked', await until(() => has(['Dot:selected', 'Art:partial'])),
    await marks());
  await script('app.activeDocument.selection = null; "cleared"');
  t.check('and a cleared selection leaves nothing marked', await until(async () => (await marks()).every((m) => m.endsWith(':current'))),
    await marks());

  // Ctrl+C, Ctrl+V, Ctrl+X and Ctrl+A in the panel run Illustrator's
  // commands: the page would keep them for itself.
  const itemCount = async () => Number(await script('app.activeDocument.pageItems.length'));
  const key = (k) => page(port, `document.getElementById('scroller').dispatchEvent(new KeyboardEvent('keydown',
    { key: ${JSON.stringify(k)}, code: 'Key' + ${JSON.stringify(k.toUpperCase())}, ctrlKey: true, bubbles: true, cancelable: true }));
    return window.__iptLayers.lastCommand;`);
  await click('Logo');
  t.check('Logo is selected for the keys', await until(async () => (await selected()) === 'Logo@Art'), await selected());
  const items = await itemCount();
  await key('c');
  await sleep(600);
  await key('v');
  t.check('Ctrl+C then Ctrl+V in the panel pastes a copy', await until(async () => (await itemCount()) === items + 1, 6000),
    { items, now: await itemCount(), state: (await ask('custom-layers-panel.state')).lastCommand });
  await sleep(600);
  await key('x');
  t.check('Ctrl+X cuts it', await until(async () => (await itemCount()) === items, 6000), { items, now: await itemCount() });
  await key('a');
  t.check('Ctrl+A selects everything that can be', await until(async () => Number(await script('app.activeDocument.selection.length')) > 3,
    6000), await selected());
  await script('app.activeDocument.close(SaveOptions.DONOTSAVECHANGES); "closed"');

  // The budget: 1,000 selected objects, both ways, in under 100 ms.
  await script(`$.evalFile(new File(${JSON.stringify(fixtures)})); iptFixtures.objects(1000)`);
  t.check('a 1,000-object document loads', await until(async () => JSON.stringify(await names()) === '["Objects"]', 60000),
    await names());
  await openRow(port, 'Objects', async () => (await names()).length === 502, { timeoutMs: 20000 });
  await page(port, `
    const scroller = document.getElementById('scroller');
    scroller.scrollTop = scroller.scrollHeight;
    for (let i = 0; i < 3; i++) await new Promise((resolve) => requestAnimationFrame(resolve));
    [...document.querySelectorAll('#rows .row.more')].forEach((r) => r.click());
    return true;`);
  t.check('all 1,000 rows show', await until(async () => (await names()).length === 1001, 20000), (await names()).length);
  await sleep(1000);
  // The first object, then Shift-click on the last.
  const panelMs = await page(port, `
    const scroller = document.getElementById('scroller');
    const rowAt = async (index) => {
      scroller.scrollTop = index * 24;
      for (let i = 0; i < 3; i++) await new Promise((resolve) => requestAnimationFrame(resolve));
      return [...document.querySelectorAll('#rows .row')].find((r) => Math.round(parseFloat(r.style.top) / 24) === index);
    };
    (await rowAt(1)).querySelector('.name').dispatchEvent(new MouseEvent('click', { bubbles: true }));
    for (let i = 0; i < 200 && !(window.__iptLayers.lastSelection && window.__iptLayers.lastSelection.cause === 'panel' &&
      window.__iptLayers.lastSelection.count === 1); i++) await new Promise((resolve) => setTimeout(resolve, 10));
    const last = await rowAt(1000);
    const start = performance.now();
    last.querySelector('.name').dispatchEvent(new MouseEvent('click', { bubbles: true, shiftKey: true }));
    for (let i = 0; i < 1000; i++) {
      const s = window.__iptLayers.lastSelection;
      if (s && s.cause === 'panel' && s.count >= 1000) return s.at - start; // the layer may count too
      await new Promise((resolve) => setTimeout(resolve, 2));
    }
    return null;`);
  const panelCore = (await ask('custom-layers-panel.state')).stats;
  t.attach('select1000', { panelMs, core: panelCore });
  const count = await script('app.activeDocument.selection.length');
  t.check('Shift-click selects 1,000 objects', Number(count) === 1000, count);
  t.check('panel to canvas and back in under 100 ms', panelMs !== null && panelMs < 100, { panelMs, panelCore });

  await script('app.activeDocument.selection = null; "cleared"');
  await until(async () => (await lastSelection())?.count === 0);
  await sleep(500);
  await script('app.executeMenuCommand("selectall"); "all"');
  t.check('1,000 selected by script show as selected', await until(async () => (await lastSelection())?.count >= 1000, 10000),
    await lastSelection());
  const canvasCore = (await ask('custom-layers-panel.state')).stats;
  t.attach('selection1000', canvasCore);
  // From Illustrator's notice to the panel's message, as for the tree.
  t.check('sent within 100 ms of the notice', canvasCore.lastSelectionMs < 100, canvasCore);

  // Scrolled away, a selection by script brings its first row into view.
  await script('app.activeDocument.selection = null; "cleared"');
  await page(port, 'const s = document.getElementById("scroller"); s.scrollTop = s.scrollHeight; return true;');
  await sleep(300);
  await script('app.activeDocument.layers[0].pathItems[0].selected = true; "first"');
  t.check('and scrolls the first selected row into view', await until(async () =>
    (await page(port, 'return document.getElementById("scroller").scrollTop;')) < 48, 5000),
    await page(port, 'return document.getElementById("scroller").scrollTop;'));

  // Off: the panel neither shows nor changes the selection.
  await ask('core.setSettings', { module: 'custom-layers-panel', patch: { syncSelection: false } });
  syncOff = true;
  t.check('with the setting off, nothing is marked', await until(async () => (await lastSelection())?.count === 0 &&
    (await marks()).length === 0, 5000), await marks());
  await page(port, `document.querySelectorAll('#rows .row')[2].querySelector('.name').dispatchEvent(new MouseEvent('click', { bubbles: true })); return true;`);
  await sleep(600);
  const still = await script('app.activeDocument.selection.length');
  t.check('and a click selects nothing', Number(still) === 1, still);
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (syncOff) await ask('core.setSettings', { module: 'custom-layers-panel', patch: { syncSelection: true } });
    await script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
  } catch {
    // the runner closes what is left before it quits
  }
}
