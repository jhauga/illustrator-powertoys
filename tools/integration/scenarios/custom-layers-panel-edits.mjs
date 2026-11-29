// window: layers
// The Custom Layers Panel, phase B, through the panel's debug port: the eye
// and lock columns, Alt-click for all the others, and rename by
// double-click. Each edit is checked against what Illustrator's scripting
// says of the document (the state the native panel shows), as one more undo
// step a person can take, named for what it did; and one app.undo() takes
// it back whole. Esc and an empty layer name change nothing, an object's
// empty name is its default again, and layers a module keeps for itself
// are refused.

import { PORTS, openRow, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const t = scenario('custom-layers-panel-edits');

const script = (body) => page(port, `
  return await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));`);
// A request of the scenario's own; an error comes back as { error }.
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
const click = (name, col, alt = false) => page(port, `
  const row = ${rowJs(name)};
  if (!row) return false;
  window.__iptT0 = performance.now();
  row.querySelector('.toggle[data-col="${col}"]').dispatchEvent(new MouseEvent('click', { bubbles: true, altKey: ${alt} }));
  return true;`);
const rename = (name, value, key) => page(port, `
  const row = ${rowJs(name)};
  if (!row) return 'no row';
  row.querySelector('.name').dispatchEvent(new MouseEvent('dblclick', { bubbles: true }));
  const input = row.querySelector('input.rename');
  if (!input) return 'no input';
  input.value = ${JSON.stringify(value)};
  window.__iptT0 = performance.now();
  input.dispatchEvent(new KeyboardEvent('keydown', { key: ${JSON.stringify(key)}, bubbles: true }));
  return row.querySelector('input.rename') ? 'input left' : 'ok';`);
const rowState = (name) => page(port, `
  const row = ${rowJs(name)};
  if (!row) return null;
  const eye = row.querySelector('.toggle[data-col="visible"]');
  const lock = row.querySelector('.toggle[data-col="locked"]');
  return { id: Number(row.dataset.id), hidden: row.classList.contains('is-hidden'), eyeOn: eye.getAttribute('aria-pressed') === 'true',
    locked: lock.classList.contains('is-on'), inheritedEye: eye.classList.contains('inherited'), fixed: eye.disabled };`);

// The document as Illustrator's scripting has it: "Notes|Art hidden|Base".
const layersNow = () => script(`var d = app.activeDocument, o = [];
  for (var i = 0; i < d.layers.length; i++) { var l = d.layers[i]; o.push(l.name + (l.visible ? "" : " hidden") + (l.locked ? " locked" : "")); }
  o.join("|")`);
const artNow = () => script(`var a = app.activeDocument.layers.getByName("Art"), o = [];
  for (var i = 0; i < a.pageItems.length; i++) { var p = a.pageItems[i]; o.push((p.name || "-") + (p.hidden ? " hidden" : "") + (p.locked ? " locked" : "")); }
  o.join("|")`);
const past = async () => {
  const s = await ask('custom-layers-panel.state');
  return s && s.undo ? s.undo.past : null;
};
const edited = () => page(port, 'const e = window.__iptLayers.lastEdited; return e && e.at > (window.__iptT0 || 0) ? e : null;');
const undo = () => script('app.undo(); "undone"');

// One edit: the document as wanted, one more undo step, named; then the
// time from the click to the core's word that it was made.
async function edit(label, act, read, want, undoLabel) {
  const before = await past();
  const acted = await act();
  const done = await until(async () => (await read()) === want);
  const word = (await until(async () => !!(await edited()), 3000)) ? await edited() : null;
  const after = await past();
  t.check(`${label}: as Illustrator has it`, acted && done, { acted, now: await read(), want });
  t.check(`${label}: one undo step, "${undoLabel}"`, after === before + 1 && word && word.label === undoLabel && word.ok,
    { before, after, word });
  if (word) t.attach(`ms ${label}`, Math.round(word.at - (await page(port, 'return window.__iptT0;'))));
  return before;
}
async function undone(label, read, want, steps) {
  await undo();
  const back = await until(async () => (await read()) === want, 4000);
  const count = await past();
  t.check(`${label}: one Undo takes it back`, back && count === steps, { now: await read(), want, count, steps });
}

let decorativeOn = false;
try {
  t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
  await script(`var d = app.documents.add(DocumentColorSpace.RGB); d.layers[0].name = "Base";
    var art = d.layers.add(); art.name = "Art";
    var logo = art.pathItems.rectangle(500, 100, 80, 80); logo.name = "Logo";
    art.pathItems.ellipse(300, 100, 40, 40);
    d.layers.add().name = "Notes"; "made"`);
  t.check('the document\'s layers show', await until(async () => JSON.stringify(await names()) === '["Notes","Art","Base"]', 15000),
    await names());
  const opening = await openRow(port, 'Art', async () => (await names()).includes('Logo'));
  t.check('the layer opens to show its objects', opening.opened, { names: await names(), ...opening });
  t.attach('opening', opening);
  await sleep(500); // the document settles before the first count

  // The eye.
  let before = await edit('hide a layer', () => click('Art', 'visible'), layersNow, 'Notes|Art hidden|Base', 'PowerToys: Hide');
  const art = await rowState('Art');
  const logo = await rowState('Logo');
  t.check('the row shows it hidden, and its objects as hidden by it', art && art.hidden && !art.eyeOn && logo && logo.inheritedEye && logo.eyeOn,
    { art, logo, rows: await names() });
  await undone('hide a layer', layersNow, 'Notes|Art|Base', before);
  t.check('and the panel follows the Undo', await until(async () => {
    const s = await rowState('Art');
    return s && !s.hidden && s.eyeOn;
  }, 4000), await rowState('Art'));

  // The lock.
  before = await edit('lock a layer', () => click('Notes', 'locked'), layersNow, 'Notes locked|Art|Base', 'PowerToys: Lock');
  t.check('the row shows the lock', (await rowState('Notes'))?.locked === true, await rowState('Notes'));
  await undone('lock a layer', layersNow, 'Notes|Art|Base', before);

  // Alt-click: all the others.
  before = await edit('Alt-click the eye', () => click('Art', 'visible', true), layersNow, 'Notes hidden|Art|Base hidden',
    'PowerToys: Hide Others');
  await edit('Alt-click it again', () => click('Art', 'visible', true), layersNow, 'Notes|Art|Base', 'PowerToys: Show All');
  await undone('Alt-click it again', layersNow, 'Notes hidden|Art|Base hidden', before + 1);
  await undone('Alt-click the eye', layersNow, 'Notes|Art|Base', before);
  before = await edit('Alt-click a lock', () => click('Base', 'locked', true), layersNow, 'Notes locked|Art locked|Base',
    'PowerToys: Lock Others');
  await undone('Alt-click a lock', layersNow, 'Notes|Art|Base', before);

  // Objects.
  before = await edit('hide an object', () => click('Logo', 'visible'), artNow, '-|Logo hidden', 'PowerToys: Hide');
  await undone('hide an object', artNow, '-|Logo', before);
  before = await edit('lock an object', () => click('Logo', 'locked'), artNow, '-|Logo locked', 'PowerToys: Lock');
  await undone('lock an object', artNow, '-|Logo', before);

  // Rename.
  before = await edit('rename a layer', () => rename('Notes', 'Comments', 'Enter').then((r) => r === 'ok'), layersNow,
    'Comments|Art|Base', 'PowerToys: Rename');
  t.check('the row shows the new name', (await names()).includes('Comments'), await names());
  await undone('rename a layer', layersNow, 'Notes|Art|Base', before);
  await until(async () => (await names()).includes('Notes'), 4000);

  const steps = await past();
  const esc = await rename('Notes', 'Nope', 'Escape');
  await sleep(800);
  t.check('Esc leaves the name as it was', esc === 'ok' && (await layersNow()) === 'Notes|Art|Base' && (await past()) === steps &&
    (await names()).includes('Notes'), { esc, now: await layersNow(), steps, past: await past(), names: await names() });
  const empty = await rename('Notes', '', 'Enter');
  await sleep(800);
  t.check('an empty name leaves a layer\'s as it was', empty === 'ok' && (await layersNow()) === 'Notes|Art|Base' &&
    (await past()) === steps && (await names()).includes('Notes'), { empty, now: await layersNow(), past: await past() });
  await edit('an object\'s empty name', () => rename('Logo', '', 'Enter').then((r) => r === 'ok'), artNow, '-|-', 'PowerToys: Rename');
  t.check('is its default name again', await until(async () => !(await names()).includes('Logo'), 3000), await names());

  // Refusals.
  const gone = await ask('custom-layers-panel.set', { id: 999999, what: 'visible', value: false });
  t.check('a row that is gone is stale', gone && gone.error === 'stale', gone);
  await ask('core.setSettings', { module: 'custom-layers-panel', patch: { showDecorativeLayers: true } });
  decorativeOn = true;
  const tagged = await ask('test.decorate', { title: 'Kept Layer', owner: 'custom-layers-panel' });
  const shown = await until(async () => (await names()).includes('Kept Layer'), 10000);
  const kept = shown ? await rowState('Kept Layer') : null;
  t.check('a layer a module keeps shows with its eye and lock off limits', tagged && tagged.tagged && kept && kept.fixed, { tagged, kept });
  const refused = kept ? await ask('custom-layers-panel.set', { id: kept.id, what: 'visible', value: false }) : null;
  t.check('and an edit of it is refused', refused && refused.error === 'refused', refused);
  await until(async () => (await names()).includes('Art'));
  await edit('Alt-click with it there', () => click('Art', 'visible', true), layersNow, 'Notes hidden|Art|Base hidden|Kept Layer',
    'PowerToys: Hide Others');
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (decorativeOn) await ask('core.setSettings', { module: 'custom-layers-panel', patch: { showDecorativeLayers: false } });
    await script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
  } catch {
    // the runner closes what is left before it quits
  }
}
