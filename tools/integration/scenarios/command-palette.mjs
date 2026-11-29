// window: palette
// The Command Palette, driven through its window's debug port: it lists
// Illustrator's own commands and the plug-ins' menu items, "select all"
// finds Select > All, Enter runs it (the rectangle on the page is selected
// afterwards) and puts the palette away, the shortcut's bridge call shows
// it again with the command first among the recent ones and times the
// show, and Esc puts it away. Documents are made and read through the
// page's own evalScript.

import { PORTS, core, page, scenario, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.palette;
const t = scenario('command-palette');

const script = (body) => page(port, `
  return await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve));`);
const state = () => core(port, 'command-palette.state');
const type = (text) => page(port, `
  const box = document.getElementById('query');
  box.value = ${JSON.stringify(text)};
  box.dispatchEvent(new Event('input', { bubbles: true }));
  return true;`);
const key = (name) => page(port, `
  document.getElementById('query').dispatchEvent(new KeyboardEvent('keydown', { key: ${JSON.stringify(name)}, bubbles: true, cancelable: true }));
  return true;`);
const results = () => page(port, `return [...document.querySelectorAll('#results .result')].map((r) => r.dataset.id);`);
const until = async (test, ms = 10000) => {
  const end = Date.now() + ms;
  while (Date.now() < end) {
    if (await test()) return true;
    await sleep(200);
  }
  return false;
};

let madeDocument = false;
try {
  t.check('the palette connects to the core',
    await waitFor(port, `document.getElementById('results') !== null && !document.getElementById('notice').textContent.includes('not answering')`,
      { timeoutMs: 90000 }), 'no page after 90 s');
  // Opened by the runner while Illustrator is not the front program, the
  // window may not keep the front; the show below checks it in front.
  t.check('the window opens', await until(async () => (await state()).open === true), await state());

  // A document with one rectangle, nothing selected.
  const made = await script(`var d = app.documents.add(DocumentColorSpace.RGB); d.pathItems.rectangle(400, 100, 80, 80); d.selection = null; d.pathItems.length + "," + d.selection.length`);
  madeDocument = made === '1,0';
  t.check('a document with a rectangle, nothing selected', madeDocument, made);

  // Its menu item, with the default key from the shortcut setting.
  const item = (await core(port, 'test.menu', { id: 'command-palette.show' })).item || {};
  t.check('Window > PowerToys > Command Palette has Ctrl+Alt+Shift+Q',
    item.cmdChar === 'Q' && /Alt\+Shift\+Ctrl\+Q$/.test(item.text || ''), item);

  const list = await core(port, 'command-palette.commands');
  const byId = new Map(list.commands.map((c) => [c.id, c]));
  const st = await state();
  t.attach('counts', { commands: list.commands.length, natives: st.natives });
  t.check('it lists Illustrator\'s own commands from the catalog', st.natives > 400 && byId.has('selectall'), st.natives);
  t.check('Select > All among them', byId.get('selectall') && byId.get('selectall').path === 'Select', byId.get('selectall'));
  t.check('and the plug-ins\' menu items, PowerToys\' own too',
    list.commands.some((c) => c.source === 'plugin') && byId.has('powertoys:swatch-guard.trust'),
    list.commands.filter((c) => c.source).length);
  t.check('but not its own menu item', !byId.has('powertoys:command-palette.show'), 'listed');

  // Search and run.
  await type('select all');
  const found = await results();
  t.check('"select all" finds Select > All first', found[0] === 'selectall', found.slice(0, 5));
  await key('Enter');
  t.check('Enter puts the palette away', await until(async () => (await state()).visible === false), await state());
  const selected = await until(async () => (await script('app.documents.length ? String(app.activeDocument.selection.length) : "none"')) === '1');
  t.check('and runs the command: the rectangle is selected', selected,
    await script('app.documents.length ? String(app.activeDocument.selection.length) : "none"'));
  const ran = await state();
  t.check('through InvokeMenuAction', ran.lastRun && ran.lastRun.id === 'selectall' && ran.lastRun.how === 'invoke', ran.lastRun);

  // The shortcut's way back: shown again, empty, the command first among the recent ones.
  await core(port, 'command-palette.show');
  t.check('the shortcut shows it again', await until(async () => (await state()).visible === true), await state());
  const again = await until(async () => (await state()).showMs.length > 0);
  const timed = await state();
  t.attach('showMs', timed.showMs);
  t.check('and the show is timed to its first frame', again, timed);
  const recent = await results();
  t.check('with an empty box, the recent command first', recent[0] === 'selectall',
    { results: recent, value: await page(port, `return document.getElementById('query').value;`) });

  // A menu item's enabled state is not current outside an open menu (Print
  // read enabled with no document open), so the list marks nothing
  // unavailable and Illustrator decides when a command runs.
  const withDocument = (await core(port, 'command-palette.commands')).commands.find((c) => c.id === 'Print');
  await script('app.activeDocument.close(SaveOptions.DONOTSAVECHANGES); "closed"');
  madeDocument = false;
  await sleep(500);
  const afterClose = await core(port, 'command-palette.commands');
  const without = afterClose.commands.find((c) => c.id === 'Print');
  t.check('the list marks no command unavailable, with or without a document',
    !!withDocument && !!without && !afterClose.commands.some((c) => c.enabled === false), { withDocument, without });

  await key('Escape');
  t.check('Esc puts it away', await until(async () => (await state()).visible === false), await state());

  // Off: the shortcut's call is refused; on again, it shows.
  await core(port, 'core.setEnabled', { module: 'command-palette', enabled: false });
  let refused = null;
  try {
    await core(port, 'command-palette.show');
  } catch (error) {
    refused = String(error && error.message ? error.message : error); // the code stays in the page
  }
  t.check('switched off, the palette does not show', /switched off/.test(refused), refused);
  await core(port, 'core.setEnabled', { module: 'command-palette', enabled: true });
  await core(port, 'command-palette.show');
  t.check('on again, it shows', await until(async () => (await state()).visible === true), await state());
  await key('Escape');
  await until(async () => (await state()).visible === false);
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (madeDocument) await script('app.activeDocument.close(SaveOptions.DONOTSAVECHANGES); "closed"');
  } catch {
    // the window is gone; the runner closes what is left before it quits
  }
}
