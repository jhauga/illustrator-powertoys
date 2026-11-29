// window: layers
// The Custom Layers Panel, phase D, through the panel's debug port, with
// pointer events as a mouse sends them: rows dragged above, below and into
// others, several at once, layers among layers and into one, and into a
// clipping group under its clipping path. Each is checked against what
// Illustrator's scripting says of the document, as one undo step that one
// app.undo() takes back whole, with every object still there. The drops
// the native panel refuses are refused here with a reason; Esc puts a drag
// back; Layers Bottom Cue puts its marker back last after a layer is
// dropped under it; and the list scrolls when a drag is held at its edge.

import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { PORTS, openRow, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const t = scenario('custom-layers-panel-move');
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
const findJs = `const find = (name) => [...document.querySelectorAll('#rows .row')].find((r) => r.querySelector('.name')?.textContent === name);`;
// A press on one row's name, a move to a point down another row (0 its top,
// 1 its bottom), and the release there; Esc before the release, if asked.
const drag = (from, to, fraction, { escape = false } = {}) => page(port, `
  ${findJs}
  const a = find(${JSON.stringify(from)});
  const b = find(${JSON.stringify(to)});
  if (!a || !b) return { missing: !a ? ${JSON.stringify(from)} : ${JSON.stringify(to)} };
  const start = a.querySelector('.name').getBoundingClientRect();
  const end = b.getBoundingClientRect();
  const x = start.left + 4;
  const y = end.top + end.height * ${fraction};
  const pointer = (type, cy, target = window) => target.dispatchEvent(new PointerEvent(type, { bubbles: true, button: 0, buttons: 1, pointerId: 7, clientX: x, clientY: cy }));
  pointer('pointerdown', start.top + start.height / 2, a.querySelector('.name'));
  pointer('pointermove', y);
  pointer('pointermove', y);
  if (${escape}) window.dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }));
  pointer('pointerup', y);
  return window.__iptLayers.lastDrop;`);
const click = (name, keys = {}) => page(port, `
  ${findJs}
  const row = find(${JSON.stringify(name)});
  if (!row) return false;
  const n = row.querySelector('.name');
  n.dispatchEvent(new PointerEvent('pointerdown', { bubbles: true, button: 0, pointerId: 8 }));
  window.dispatchEvent(new PointerEvent('pointerup', { bubbles: true, button: 0, pointerId: 8 }));
  n.dispatchEvent(new MouseEvent('click', { bubbles: true, ...${JSON.stringify(keys)} }));
  return true;`);
const open = (name) => page(port, `
  ${findJs}
  const row = find(${JSON.stringify(name)});
  if (!row || row.getAttribute('aria-expanded') === 'true') return !!row;
  row.querySelector('.caret').click();
  return true;`);
const note = () => page(port, `const n = document.getElementById('note'); return n.hidden ? '' : n.textContent;`);
const clearNote = () => page(port, `document.getElementById('note').hidden = true; return true;`);

// The document as Illustrator's scripting has it: each container's own
// children, top first, by name ("-" for none), and every object counted.
const shape = () => script(`(function () {
  var d = app.activeDocument;
  function kids(c) {
    var o = [];
    for (var i = 0; i < c.pageItems.length; i++) {
      var p = c.pageItems[i];
      if (p.parent.typename === c.typename && p.parent.name === c.name) o.push(p.name || "-");
    }
    return o.join(",");
  }
  var layers = [];
  for (var i = 0; i < d.layers.length; i++) {
    var l = d.layers[i], subs = [];
    for (var j = 0; j < l.layers.length; j++) subs.push(l.layers[j].name);
    layers.push(l.name + (subs.length ? "[" + subs.join(",") + "]" : ""));
  }
  var art = d.layers.getByName("Art");
  var out = { layers: layers.join("|"), art: kids(art), base: "", pair: kids(art.groupItems.getByName("Pair")),
    masked: kids(art.groupItems.getByName("Masked")), objects: d.pageItems.length, clip: art.groupItems.getByName("Masked").pageItems[0].clipping };
  try { out.base = kids(d.layers.getByName("Base")); } catch (e) { out.base = kids(art.layers.getByName("Base")); }
  return out.layers + "#" + out.art + "#" + out.base + "#" + out.pair + "#" + out.masked + "#" + out.objects + "#" + out.clip;
})()`);
const past = async () => {
  const s = await ask('custom-layers-panel.state');
  return s && s.undo ? s.undo.past : null;
};
const parse = (text) => {
  const [layers, art, base, pair, masked, objects, clip] = String(text).split('#');
  return { layers, art, base, pair, masked, objects: Number(objects), clip: clip === 'true' };
};

let start = null; // the document as made
let objects = 0;
// A drop that moves rows: the document as wanted, one undo step, every
// object still there, and one Undo back to the start.
async function moved(label, act, want) {
  const before = await past();
  const lastDrop = await act();
  const done = await until(async () => {
    const now = parse(await shape());
    return Object.entries(want).every(([k, v]) => now[k] === v);
  });
  const now = parse(await shape());
  const after = await past();
  t.check(`${label}: as Illustrator has it`, done, { lastDrop, now, want });
  t.check(`${label}: one undo step, nothing lost`, after === before + 1 && now.objects === objects, { before, after, objects: now.objects });
  await script('app.undo(); "u"');
  const back = await until(async () => (await shape()) === start, 4000);
  t.check(`${label}: one Undo takes it back`, back, { now: parse(await shape()), start: parse(start) });
  await until(async () => (await past()) === before, 2000);
}
// A drop refused: a reason at the panel's foot, and nothing changed.
async function refused(label, act, reason) {
  await clearNote();
  const before = await past();
  const lastDrop = await act();
  await until(async () => (await note()) !== '', 3000);
  await sleep(400);
  const said = await note();
  t.check(`${label}: refused`, reason.test(said) && (await shape()) === start && (await past()) === before,
    { said, lastDrop, now: parse(await shape()) });
}

let bottomCue = false;
let decorative = false;
try {
  t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
  await script(`var d = app.documents.add(DocumentColorSpace.RGB); d.layers[0].name = "Base";
    d.layers[0].pathItems.rectangle(700, 50, 300, 300).name = "Paper";
    var art = d.layers.add(); art.name = "Art";
    art.pathItems.rectangle(500, 100, 80, 80).name = "Logo";
    art.pathItems.ellipse(300, 100, 40, 40).name = "Dot";
    var g = art.groupItems.add(); g.name = "Pair"; g.pathItems.ellipse(200, 300, 30, 30); g.pathItems.ellipse(200, 350, 30, 30);
    var ring = art.compoundPathItems.add(); ring.name = "Ring"; ring.pathItems.ellipse(400, 400, 60, 60); ring.pathItems.ellipse(390, 410, 40, 40);
    var m = art.groupItems.add(); m.name = "Masked"; m.pathItems.ellipse(600, 300, 50, 50);
    var edge = m.pathItems.rectangle(610, 290, 40, 40); edge.name = "Edge"; m.clipped = true;
    var notes = d.layers.add(); notes.name = "Notes"; notes.pathItems.rectangle(600, 400, 20, 20).name = "Hint";
    notes.locked = true; d.selection = null; "made"`);
  t.check('the document\'s layers show', await until(async () => JSON.stringify(await names()) === '["Notes","Art","Base"]', 15000),
    await names());
  const opening = await openRow(port, 'Art',
    async () => JSON.stringify(await names()) === '["Notes","Art","Masked","Ring","Pair","Dot","Logo","Base"]');
  t.check('Art opens', opening.opened, { names: await names(), ...opening });
  t.attach('opening', opening);
  await sleep(500);
  start = await shape();
  objects = parse(start).objects;
  t.attach('start', parse(start));
  t.check('as made: Edge clips Masked', parse(start).clip && parse(start).masked === 'Edge,-', parse(start));

  await moved('drag an object above a group', () => drag('Logo', 'Pair', 0.1), { art: 'Masked,Ring,Logo,Pair,Dot' });
  await moved('below an object', () => drag('Dot', 'Logo', 0.8), { art: 'Masked,Ring,Pair,Logo,Dot' });
  await moved('into a group', () => drag('Dot', 'Pair', 0.5), { art: 'Masked,Ring,Pair,Logo', pair: 'Dot,-,-' });
  await moved('into another layer', () => drag('Dot', 'Base', 0.5), { art: 'Masked,Ring,Pair,Logo', base: 'Dot,Paper' });
  await moved('into a clipping group, under its clipping path', () => drag('Logo', 'Masked', 0.5),
    { masked: 'Edge,Logo,-', clip: true });
  await click('Logo');
  await click('Dot', { ctrlKey: true });
  await until(async () => (await page(port, 'return window.__iptLayers.lastSelection;'))?.count === 2, 4000);
  await moved('two selected rows together, in their order', () => drag('Dot', 'Base', 0.5),
    { art: 'Masked,Ring,Pair', base: 'Dot,Logo,Paper' });
  await moved('a layer above another', () => drag('Base', 'Notes', 0.1), { layers: 'Base|Notes|Art' });
  await moved('a layer into another', () => drag('Base', 'Art', 0.5), { layers: 'Notes|Art[Base]' });

  // Refused, as the native panel refuses them.
  await refused('an object at the top level', () => drag('Dot', 'Notes', 0.1), /inside a layer/);
  await refused('into a locked layer', () => drag('Dot', 'Notes', 0.5), /locked/);
  await refused('a layer into a group', () => drag('Base', 'Pair', 0.5), /layer cannot go inside a group/);
  await open('Masked');
  await until(async () => (await names()).includes('Edge'));
  await refused('a clipping path out of its group', () => drag('Edge', 'Logo', 0.8), /clipping path stays/);
  const ids = await page(port, `return Object.fromEntries([...document.querySelectorAll('#rows .row')].filter((r) => r.dataset.id).map((r) => [r.querySelector('.name').textContent, Number(r.dataset.id)]));`);
  const compound = await ask('custom-layers-panel.move', { ids: [ids.Dot], target: ids.Ring, place: 'into' });
  t.check('into a compound path: refused', compound.error === 'refused' && /layer or a group/.test(compound.message), compound);
  const itself = await ask('custom-layers-panel.move', { ids: [ids.Art], target: ids.Pair, place: 'into' });
  t.check('a layer into its own group: refused', itself.error === 'refused', itself);
  const escaped = await drag('Dot', 'Base', 0.5, { escape: true });
  await sleep(600);
  t.check('Esc puts a drag back', escaped && escaped.commit === false && (await shape()) === start, { escaped, now: parse(await shape()) });

  // Layers Bottom Cue keeps its marker last, after a layer dropped under it.
  await ask('core.setEnabled', { module: 'layers-bottom-cue', enabled: true });
  bottomCue = true;
  await ask('core.setSettings', { module: 'custom-layers-panel', patch: { showDecorativeLayers: true } });
  decorative = true;
  const marker = await until(async () => (await names()).length === 4, 10000);
  const shown = await names();
  t.check('with its marker listed', marker, shown);
  if (marker) {
    const before = await past();
    const t0 = await page(port, 'return performance.now();');
    await drag('Base', shown[3], 0.9);
    const last = async () => script('var d = app.activeDocument; d.layers[d.layers.length - 1].name + "|" + d.layers[d.layers.length - 2].name');
    const made = await until(async () => {
      const e = await page(port, 'return window.__iptLayers.lastEdited;');
      return e && e.at > t0 && e.label === 'PowerToys: Move' && e.changed === 1 && e.ok;
    }, 5000);
    const repaired = await until(async () => (await last()) === `${shown[3]}|Base`, 8000);
    t.check('a layer dropped under the marker: it moves, and the marker is put back last', made && repaired,
      { made, last: await last(), edited: await page(port, 'return window.__iptLayers.lastEdited;') });
    const after = await past();
    await script('app.undo(); "u"');
    const order = () => script('var d = app.activeDocument, o = []; for (var i = 0; i < d.layers.length; i++) o.push(d.layers[i].name); o.join("|")');
    const undone = await until(async () => (await order()) === `Notes|Art|Base|${shown[3]}`, 4000);
    t.check('one undo step for the drop and the repair, and one Undo takes back both', after === before + 1 && undone &&
      (await past()) === before, { before, after, now: await past(), order: await order() });
  }
  await ask('core.setEnabled', { module: 'layers-bottom-cue', enabled: false });
  bottomCue = false;
  await ask('core.setSettings', { module: 'custom-layers-panel', patch: { showDecorativeLayers: false } });
  decorative = false;

  // Held at the bottom edge with 1,000 layers, the list scrolls.
  await script(`$.evalFile(new File(${JSON.stringify(fixtures)})); iptFixtures.layers(1000)`);
  await until(async () => (await names()).length === 1000, 60000);
  await sleep(1000);
  const scrolled = await page(port, `
    const scroller = document.getElementById('scroller');
    scroller.scrollTop = 0;
    await new Promise((resolve) => requestAnimationFrame(resolve));
    const row = [...document.querySelectorAll('#rows .row')].find((r) => Math.round(parseFloat(r.style.top)) === 0);
    const name = row.querySelector('.name');
    const box = scroller.getBoundingClientRect();
    const pointer = (type, cy, target = window) => target.dispatchEvent(new PointerEvent(type, { bubbles: true, button: 0, buttons: 1, pointerId: 9, clientX: box.left + 60, clientY: cy }));
    pointer('pointerdown', name.getBoundingClientRect().top + 5, name);
    pointer('pointermove', box.bottom - 4);
    await new Promise((resolve) => setTimeout(resolve, 600));
    const top = scroller.scrollTop;
    window.dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }));
    pointer('pointerup', box.bottom - 4);
    return { top, drop: window.__iptLayers.lastDrop };`);
  t.attach('edgeScroll', scrolled);
  t.check('a drag held at the bottom edge scrolls the list, and Esc ends it', scrolled.top > 200 && scrolled.drop.commit === false, scrolled);
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (bottomCue) await ask('core.setEnabled', { module: 'layers-bottom-cue', enabled: false });
    if (decorative) await ask('core.setSettings', { module: 'custom-layers-panel', patch: { showDecorativeLayers: false } });
    await script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
  } catch {
    // the runner closes what is left before it quits
  }
}
