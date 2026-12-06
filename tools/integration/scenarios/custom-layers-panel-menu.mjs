// window: layers
// The Custom Layers Panel's own menu, through the panel's debug port: its
// items, each switch as the module's setting, Power Rename (the preview as
// you type, every name given as one undo step that one app.undo() takes
// back, an error for a regular expression that is not one, a layer's empty
// name left out), and Group Keeps Top Layer Name with Object > Group run as
// a menu command. Each result is checked against Illustrator's scripting.
// The Alt-drag copy and the Pathfinder panel need a person's mouse: rows 80
// to 87 of the panel's manual checklist.

import { PORTS, openRow, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.layers;
const MODULE = 'custom-layers-panel';
const t = scenario('custom-layers-panel-menu');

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
const menu = () => page(port, 'return window.__iptLayers.menu;');
const choose = (id) => page(port, `window.__iptLayers.chooseMenu(${JSON.stringify(id)}); return true;`);
const setting = async (key) => ((await ask('core.getSettings', { module: MODULE })).values || {})[key];
const past = async () => {
  const s = await ask(`${MODULE}.state`);
  return s && s.undo ? s.undo.past : null;
};
const undo = () => script('app.undo(); "undone"');
const layersNow = () => script(`var d = app.activeDocument, o = [];
  for (var i = 0; i < d.layers.length; i++) o.push(d.layers[i].name);
  o.join("|")`);
// Art's objects top first, a group as "{name: children}".
const artNow = () => script(`function n(p) {
    if (p.typename === "GroupItem") { var c = []; for (var j = 0; j < p.pageItems.length; j++) c.push(n(p.pageItems[j])); return "{" + (p.name || "-") + ": " + c.join(",") + "}"; }
    return p.name || "-";
  }
  var a = app.activeDocument.layers.getByName("Art"), o = [];
  for (var i = 0; i < a.pageItems.length; i++) o.push(n(a.pageItems[i]));
  o.join("|")`);

// The sheet, as a person would use it.
const sheetOpen = () => page(port, 'return !document.getElementById("sheet").hidden;');
const type = (index, value) => page(port, `
  const input = document.querySelectorAll('#sheet input[type=text]')[${index}];
  if (!input) return false;
  input.value = ${JSON.stringify(value)};
  input.dispatchEvent(new Event('input', { bubbles: true }));
  return true;`);
const tick = (label) => page(port, `
  const input = [...document.querySelectorAll('#sheet .sheet-check')].find((l) => l.textContent.trim().startsWith(${JSON.stringify(label)}))?.querySelector('input');
  if (!input) return false;
  input.click();
  return input.checked;`);
const pickCase = (value) => page(port, `
  const select = document.querySelector('#sheet select');
  select.value = ${JSON.stringify(value)};
  select.dispatchEvent(new Event('change', { bubbles: true }));
  return select.value;`);
const preview = () => page(port, `return {
  rows: [...document.querySelectorAll('#sheet .sheet-row')].map((li) => li.querySelector('.sheet-from') ? li.querySelector('.sheet-from').textContent + ' > ' + li.querySelector('.sheet-to').textContent + (li.classList.contains('is-problem') ? ' !' : '') : li.textContent),
  summary: document.querySelector('#sheet .sheet-summary')?.textContent,
  error: document.querySelector('#sheet .sheet-error')?.hidden ? '' : document.querySelector('#sheet .sheet-error')?.textContent,
  go: !document.querySelector('#sheet .button.primary')?.disabled,
};`);
const rename = () => page(port, `
  window.__iptT0 = performance.now();
  document.querySelector('#sheet .button.primary').click();
  return !document.getElementById('sheet').hidden;`);
const escape = () => page(port, `
  document.querySelector('#sheet .sheet-panel').dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }));
  return document.getElementById('sheet').hidden;`);
const edited = () => page(port, 'const e = window.__iptLayers.lastEdited; return e && e.at > (window.__iptT0 || 0) ? e : null;');

const SWITCHES = ['dragCopyMovesDown', 'pathfinderKeepsTopName', 'groupKeepsTopName'];

try {
  t.check('the panel connects to the core', await waitFor(port, `!!window.__iptLayers`, { timeoutMs: 90000 }), 'no page after 90 s');
  for (const key of SWITCHES) await ask('core.setSettings', { module: MODULE, patch: { [key]: false } });

  // The menu with no document.
  t.check('the panel sets its menu', await until(async () => /<Menu>.*<\/Menu>/.test((await menu()) || ''), 10000), await menu());
  const empty = await menu();
  t.check('Power Rename is dimmed with no document', /Id="powerRename" Label="Power Rename…" Enabled="false"/.test(empty), empty);
  t.check('the three switches and Panel Settings are there, unchecked', SWITCHES.every((k) => new RegExp(`Id="${k}" Label="[^"]+" Enabled="true" Checked="false"`).test(empty)) &&
    /Id="settings" Label="Panel Settings…"/.test(empty), empty);
  await choose('powerRename');
  t.check('and choosing it opens nothing', !(await sheetOpen()), 'the sheet opened');

  // A switch is the module's setting, both ways.
  await choose('groupKeepsTopName');
  t.check('a switch turns its setting on', await until(async () => (await setting('groupKeepsTopName')) === true, 5000),
    await setting('groupKeepsTopName'));
  t.check('and shows checked', await until(async () => /Id="groupKeepsTopName" Label="[^"]+" Enabled="true" Checked="true"/.test(await menu()), 5000),
    await menu());
  await ask('core.setSettings', { module: MODULE, patch: { groupKeepsTopName: false } });
  t.check('the menu follows the settings page', await until(async () => /Id="groupKeepsTopName" Label="[^"]+" Enabled="true" Checked="false"/.test(await menu()), 5000),
    await menu());

  // A document: Art holds Leaf (top), Stem and an unnamed circle.
  await script(`var d = app.documents.add(DocumentColorSpace.RGB); d.layers[0].name = "Base";
    var art = d.layers.add(); art.name = "Art";
    art.pathItems.ellipse(300, 300, 40, 40);
    art.pathItems.rectangle(500, 100, 80, 80).name = "Stem";
    art.pathItems.rectangle(450, 150, 80, 80).name = "Leaf";
    d.layers.add().name = "Notes"; d.selection = null; "made"`);
  t.check('the document\'s layers show', await until(async () => JSON.stringify(await names()) === '["Notes","Art","Base"]', 15000),
    await names());
  t.check('Power Rename is offered with a document', await until(async () => /Id="powerRename" Label="Power Rename…" Enabled="true"/.test(await menu()), 5000),
    await menu());
  const opening = await openRow(port, 'Art', async () => (await names()).includes('Leaf'));
  t.check('Art opens', opening.opened, { names: await names(), ...opening });
  await sleep(500);

  // Power Rename: the two selected objects, numbered.
  await script(`var a = app.activeDocument.layers.getByName("Art"); app.activeDocument.selection = null;
    a.pathItems.getByName("Leaf").selected = true; a.pathItems.getByName("Stem").selected = true; "selected"`);
  t.check('the selection shows in the panel', await until(async () => (await page(port, 'return window.__iptLayers.lastSelection?.count;')) === 2, 5000),
    await page(port, 'return window.__iptLayers.lastSelection;'));
  await choose('powerRename');
  t.check('Power Rename opens its sheet', await sheetOpen(), 'no sheet');
  // The keyboard for a docked panel's page, which a menu choice leaves in
  // Illustrator: the core finds the page among those shown, by its size,
  // and clicks its corner, the sheet's margin, which leaves the focus in
  // Find. The run cannot say which tab of its dock is in front, so the
  // answer is kept rather than checked (the checklist's row 79a).
  const rect = await page(port, `const d = window.devicePixelRatio || 1, px = (n) => Math.round(n * d);
    return { left: px(screenX), top: px(screenY), width: px(innerWidth), height: px(innerHeight) };`);
  const found = await ask('core.focusPage', rect);
  t.check('core.focusPage answers whether it found the page', typeof found.focused === 'boolean', found);
  t.attach('focus page', { ...rect, ...found });
  t.check('and no page where there is none', (await ask('core.focusPage', { left: 0, top: 0, width: 3, height: 3 })).focused === false, 'focused');
  await sleep(500);
  t.check('the sheet keeps the focus in Find', await page(port, 'return document.activeElement === document.querySelector(".sheet-panel input.input");'),
    await page(port, 'return document.activeElement && (document.activeElement.placeholder || document.activeElement.tagName);'));
  await type(1, 'Part ${padding=2}');
  let shown = await preview();
  t.check('the preview: the selected rows, numbered top first', JSON.stringify(shown.rows) === '["Leaf > Part 01","Stem > Part 02"]' &&
    shown.summary === '2 names change.' && shown.go, shown);
  let before = await past();
  const stillOpen = await rename();
  t.check('Rename closes the sheet', !stillOpen, 'still open');
  t.check('the rows show the new names', await until(async () => {
    const n = await names();
    return n.includes('Part 01') && n.includes('Part 02');
  }, 3000), await names());
  t.check('Illustrator has them', await until(async () => (await artNow()) === 'Part 01|Part 02|-', 5000), await artNow());
  const word = (await until(async () => !!(await edited()), 4000)) ? await edited() : null;
  t.check('as one undo step, "PowerToys: Power Rename"', word && word.ok && word.label === 'PowerToys: Power Rename' &&
    word.changed === 2 && (await past()) === before + 1, { word, before, after: await past() });
  if (word) t.attach('ms power rename', Math.round(word.at - (await page(port, 'return window.__iptT0;'))));
  await undo();
  t.check('one Undo takes every name back', await until(async () => (await artNow()) === 'Leaf|Stem|-', 4000) && (await past()) === before,
    { art: await artNow(), past: await past(), before });

  // A regular expression that is not one; Esc.
  await choose('powerRename');
  await tick('Regular expression');
  await type(0, '(');
  shown = await preview();
  t.check('a regular expression that is not one is said, and Rename is off', /^Find is not a regular expression/.test(shown.error) && !shown.go, shown);
  await tick('Regular expression');
  t.check('Esc closes the sheet', await escape(), 'still open');
  t.check('and renames nothing', (await artNow()) === 'Leaf|Stem|-' && (await past()) === before, { art: await artNow(), past: await past() });

  // Every layer shown, in capitals; objects left alone.
  await script('app.activeDocument.selection = null; "none"');
  await until(async () => (await page(port, 'return window.__iptLayers.lastSelection?.count;')) === 0, 3000);
  await choose('powerRename');
  const all = await page(port, 'return [...document.querySelectorAll("#sheet input[type=radio]")].find((r) => r.checked)?.value;');
  t.check('with nothing selected, it renames every row shown', all === 'all', all);
  await type(0, '');
  await type(1, '');
  await tick('Objects');
  await pickCase('upper');
  shown = await preview();
  t.check('the preview: each layer in capitals', JSON.stringify(shown.rows) === '["Notes > NOTES","Art > ART","Base > BASE"]', shown);
  before = await past();
  await rename();
  t.check('the layers are renamed, as one undo step', await until(async () => (await layersNow()) === 'NOTES|ART|BASE', 5000) &&
    (await until(async () => (await past()) === before + 1, 3000)), { layers: await layersNow(), past: await past(), before });
  t.check('and the objects are not', (await artNow()) === 'Leaf|Stem|-', await artNow());
  await undo();
  t.check('one Undo takes them back', await until(async () => (await layersNow()) === 'Notes|Art|Base', 4000), await layersNow());

  // A layer's empty name is left out.
  await until(async () => (await names()).includes('Notes'), 4000);
  await choose('powerRename');
  await pickCase('none');
  await type(0, 'Notes');
  shown = await preview();
  t.check('a layer left with no name is shown as a problem, and nothing to rename', JSON.stringify(shown.rows) === '["Notes > A layer needs a name. !"]' &&
    !shown.go && /cannot/.test(shown.summary), shown);
  await escape();
  // The sheet keeps what was typed for the next opening: back to defaults.
  await choose('powerRename');
  await type(0, '');
  await tick('Objects');
  await escape();

  // Group Keeps Top Layer Name, with Object > Group as the menu runs it.
  // Selected in one script and grouped in the next, once Illustrator has
  // idled (the panel has seen the selection): a script that selects and
  // groups at once, soon after an Undo, gets no group from Illustrator,
  // with or without the switch.
  const selectCount = () => page(port, 'return window.__iptLayers.lastSelection?.count;');
  const pick = async (body, count) => {
    await script(`var d = app.activeDocument, a = d.layers.getByName("Art"); d.selection = null; ${body} "selected"`);
    await until(async () => (await selectCount()) === count, 4000);
    await sleep(300);
  };
  const leafStem = 'a.pathItems.getByName("Leaf").selected = true; a.pathItems.getByName("Stem").selected = true;';
  const group = async () => {
    const steps = await past();
    await script('app.executeMenuCommand("group"); "grouped"');
    return steps;
  };
  const undoTo = async (want) => {
    for (let i = 0; i < 6 && (await artNow()) !== want; i++) {
      await undo();
      await sleep(300);
    }
    await sleep(500);
    return (await artNow()) === want;
  };
  await pick(leafStem, 2);
  before = await group();
  t.check('with the switch off, a new group is <Group>', await until(async () => (await artNow()) === '{-: Leaf,Stem}|-', 4000) &&
    (await past()) === before + 1, { art: await artNow(), past: await past(), before });
  await undoTo('Leaf|Stem|-');
  await choose('groupKeepsTopName');
  await until(async () => (await setting('groupKeepsTopName')) === true, 5000);
  await pick(leafStem, 2);
  before = await group();
  t.check("with Group Keeps Top Layer Name on, the group takes its top object's name", await until(async () => (await artNow()) === '{Leaf: Leaf,Stem}|-', 5000),
    await artNow());
  t.check('in the same undo step as the group', (await past()) === before + 1, { past: await past(), before });
  t.attach('switches', (await ask(`${MODULE}.state`)).switches);
  await undo();
  t.check('one Undo takes back the group and its name', await until(async () => (await artNow()) === 'Leaf|Stem|-', 4000) && (await past()) === before,
    { art: await artNow(), past: await past(), before });
  await sleep(500);

  // An unnamed top object: the first name below it.
  await pick('a.pathItems[2].zOrder(ZOrderMethod.BRINGTOFRONT); a.pathItems[0].selected = true; a.pathItems.getByName("Stem").selected = true;', 2);
  t.check('the unnamed object is on top, with Stem selected', (await artNow()) === '-|Leaf|Stem', await artNow());
  await group();
  t.check('with the top object unnamed, the group takes the first name below it', await until(async () => (await artNow()) === '{Stem: -,Stem}|Leaf', 5000),
    await artNow());
  t.check('and Art is back as it was after Undo', await undoTo('Leaf|Stem|-'), await artNow());

  // Pathfinder Keeps Top Layer Name does not name a group.
  await ask('core.setSettings', { module: MODULE, patch: { groupKeepsTopName: false, pathfinderKeepsTopName: true } });
  await until(async () => (await setting('pathfinderKeepsTopName')) === true, 5000);
  await pick('', 0);
  await pick(leafStem, 2);
  await group();
  t.check('Pathfinder Keeps Top Layer Name leaves a new group as Illustrator names it', await until(async () => (await artNow()) === '{-: Leaf,Stem}|-', 4000) &&
    (await sleep(800), (await artNow()) === '{-: Leaf,Stem}|-'), await artNow());
  t.attach('art at the end', await artNow());
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    await page(port, 'document.getElementById("sheet").hidden || window.__iptLayers && document.querySelector("#sheet .sheet-panel")?.dispatchEvent(new KeyboardEvent("keydown", { key: "Escape", bubbles: true })); return true;');
    await ask('core.setSettings', { module: MODULE, patch: { dragCopyMovesDown: false, pathfinderKeepsTopName: false, groupKeepsTopName: false } });
    await script('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
  } catch {
    // the runner closes what is left before it quits
  }
}
