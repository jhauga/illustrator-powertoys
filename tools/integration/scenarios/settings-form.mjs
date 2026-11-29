// window: settings
// The settings window's form, driven through its debug port: every control
// type is there, changes apply 300 ms after the last one, refused values
// show the core's message and are not saved, visibleWhen and the Advanced
// group work, key capture stores canonical names, Reset puts the defaults
// back, About shows VERSION, the theme follows the setting, and Welcome
// lists every module. Uses the template module of test builds.

import { mkdirSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { PORTS, core, page, scenario, screenshot, sleep, waitFor } from '../lib/ui.mjs';

const port = PORTS.settings;
const t = scenario('settings-form');
const repo = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const shots = join(repo, 'build', 'integration');

const setText = (key, text, selector = 'input') => page(port, `
  const input = document.querySelector('.field[data-key="${key}"] ${selector}');
  input.focus();
  input.value = ${JSON.stringify(text)};
  input.dispatchEvent(new Event('input', { bubbles: true }));
  return true;`);
const fieldError = (key) => page(port, `
  const e = document.querySelector('.field[data-key="${key}"] .field-error');
  return e && !e.hidden ? e.textContent : '';`);
// A refusal's message can come a moment after the value: wait for it.
const errorLike = async (key, pattern, ms = 3000) => {
  const until = Date.now() + ms;
  let text = await fieldError(key);
  while (!pattern.test(text) && Date.now() < until) {
    await sleep(100);
    text = await fieldError(key);
  }
  return text;
};
const template = async () => (await core(port, 'core.getSettings', { module: 'template' })).values;
const click = (selector) => page(port, `document.querySelector(${JSON.stringify(selector)}).click(); return true;`);
const keys = (selector, events) => page(port, `
  const box = document.querySelector(${JSON.stringify(selector)});
  box.focus();
  for (const [type, key, code] of ${JSON.stringify(events)}) {
    box.dispatchEvent(new KeyboardEvent(type, { key, code, bubbles: true, cancelable: true }));
  }
  return box.value;`);

async function run() {
  t.check('the window connects to the core',
    await waitFor(port, `document.querySelector('#root.app') !== null`, { timeoutMs: 90000 }), 'no .app after 90 s');

  original = (await core(port, 'core.getSettings', { module: 'core' })).values;
  t.attach('coreBefore', original);
  const info = await core(port, 'core.getInfo');

  await click('[data-nav="about"]');
  const version = await page(port, `return document.querySelector('[data-fact="version"]').textContent;`);
  t.check('About shows the version from VERSION', version === process.env.IPT_EXPECTED_VERSION,
    { shown: version, expected: process.env.IPT_EXPECTED_VERSION });

  const modules = (await core(port, 'core.listModules')).modules;
  await click('[data-nav="welcome"]');
  const listed = await page(port, `return document.querySelectorAll('.welcome-item').length;`);
  t.check('Welcome lists every module', listed === modules.length, { listed, modules: modules.length });

  if (!info.testHooks || !modules.some((m) => m.id === 'template')) {
    t.check('the template module is there (test builds)', false, modules.map((m) => m.id));
    return;
  }

  await core(port, 'core.resetSettings', { module: 'template' });
  await click('[data-nav="template"]');
  t.check('the template page shows its form',
    await waitFor(port, `document.querySelector('.field[data-key="greeting"]') !== null`, { timeoutMs: 10000 }), 'no form');

  const types = await page(port, `return [...document.querySelectorAll('.field')].map((f) => f.dataset.type);`);
  for (const type of ['boolean', 'integer', 'number', 'enum', 'string', 'stringList', 'path', 'keyCombo', 'color']) {
    t.check(`a ${type} control`, types.includes(type), types);
  }
  t.check('experimental settings stay hidden while showExperimental is off',
    !(await page(port, `return document.querySelector('.field[data-key="preview"]') !== null;`)), 'preview shown');
  t.check('advanced settings sit under Advanced',
    await page(port, `return document.querySelector('details.advanced .field[data-key="color"]') !== null;`), 'no Advanced group');

  // Live apply: not before 300 ms of quiet, then saved.
  await setText('greeting', 'Hello there');
  await sleep(100);
  const early = (await template()).greeting;
  await sleep(700);
  const late = (await template()).greeting;
  t.check('a change waits for a pause in typing', early === 'Hello', early);
  t.check('then it is saved', late === 'Hello there', late);

  // A refused value: the core's message, nothing saved; then a good one.
  await setText('speed', '9', 'input.number');
  await sleep(700);
  const refused = await fieldError('speed');
  t.check("a refused value shows the core's message under the field", /at most 5/.test(refused), refused);
  t.check('and is not saved', (await template()).speed === 2, (await template()).speed);
  await setText('speed', '3.5', 'input.number');
  await sleep(700);
  t.check('a good value clears the message', (await fieldError('speed')) === '', await fieldError('speed'));
  t.check('and is saved', (await template()).speed === 3.5, (await template()).speed);

  // visibleWhen, radios and the dropdown.
  const toneHidden = () => page(port, `return document.querySelector('.field[data-key="tone"]').hidden;`);
  t.check('Tone is hidden while Mode is Plain', await toneHidden(), 'shown');
  await click('#f-template-mode-1');
  await sleep(400);
  t.check('a radio applies at once', (await template()).mode === 'fancy', (await template()).mode);
  t.check('and Tone shows', !(await toneHidden()), 'still hidden');
  await page(port, `const s = document.querySelector('#f-template-tone'); s.value = '2'; s.dispatchEvent(new Event('change')); return true;`);
  await sleep(400);
  t.check('a dropdown applies at once', (await template()).tone === 'bold', (await template()).tone);

  await click('.field[data-key="showCount"] .switch');
  await sleep(400);
  t.check('a switch applies at once', (await template()).showCount === false, (await template()).showCount);

  // The list editor.
  await click('.field[data-key="names"] .list-control > .button');
  await setText('names', 'Logo', 'li:last-child input');
  await sleep(700);
  t.check('a list item is added', JSON.stringify((await template()).names) === '["Brand *","Logo"]', (await template()).names);
  await setText('names', 'Logo1', 'li:last-child input');
  await sleep(700);
  const misfit = await errorLike('names', /expected form/);
  t.check('a list item that does not fit is refused', /expected form/.test(misfit), misfit);
  await click('.field[data-key="names"] li:last-child .button');
  await sleep(500);
  t.check('a list item is removed', JSON.stringify((await template()).names) === '["Brand *"]', (await template()).names);

  // Folders are stored normalized; relative ones are refused.
  await setText('folder', 'c:/Temp/ipt//');
  await sleep(700);
  t.check('a folder is stored normalized', (await template()).folder === 'C:\\Temp\\ipt', (await template()).folder);
  await setText('folder', 'Snapshots');
  await sleep(700);
  const relative = await errorLike('folder', /full folder path/);
  t.check('a relative folder is refused', /full folder path/.test(relative), relative);

  // Key capture: modifiers in the order pressed; a shortcut needs a key.
  const held = await keys('#f-template-holdKeys', [
    ['keydown', 'Shift', 'ShiftLeft'], ['keydown', 'Alt', 'AltLeft'], ['keyup', 'Shift', 'ShiftLeft'], ['keyup', 'Alt', 'AltLeft']]);
  await sleep(400);
  t.check('held keys are stored by canonical name, in order', JSON.stringify((await template()).holdKeys) === '["Shift","Alt"]',
    { stored: (await template()).holdKeys, shown: held });
  t.check('and shown joined by a plus sign', held === 'Shift + Alt', held);
  await keys('#f-template-shortcut', [
    ['keydown', 'Control', 'ControlLeft'], ['keydown', 'k', 'KeyK'], ['keyup', 'k', 'KeyK'], ['keyup', 'Control', 'ControlLeft']]);
  await sleep(400);
  t.check('a shortcut is stored', JSON.stringify((await template()).shortcut) === '["Ctrl","K"]', (await template()).shortcut);
  await click('.field[data-key="shortcut"] .button');
  await sleep(400);
  t.check('Clear empties it', JSON.stringify((await template()).shortcut) === '[]', (await template()).shortcut);

  // A color under Advanced.
  await page(port, `document.querySelector('details.advanced').open = true; return true;`);
  await setText('color', '#abc', 'input.hex');
  await sleep(700);
  t.check('a hex color is stored in full', (await template()).color === '#AABBCC', (await template()).color);

  // Themes, with pictures for review.
  mkdirSync(shots, { recursive: true });
  for (const theme of ['light', 'dark']) {
    await core(port, 'core.setSettings', { module: 'core', patch: { theme } });
    const shown = await waitFor(port, `document.documentElement.dataset.theme === '${theme}'`, { timeoutMs: 5000 });
    t.check(`the ${theme} theme applies`, shown, theme);
    await page(port, `window.scrollTo(0, 0); document.querySelector('#page').scrollTop = 0; return true;`);
    t.attach(`screenshot-${theme}`, await screenshot(port, join(shots, `settings-template-${theme}.png`)));
  }

  await click('.page .actions .button'); // Reset to defaults
  await sleep(600);
  const reset = await template();
  t.check('Reset puts every default back', reset.greeting === 'Hello' && reset.speed === 2 && reset.mode === 'plain', reset);
  t.check('and clears the messages', (await fieldError('folder')) === '', await fieldError('folder'));

}

// Whatever happened, the core's settings go back as they were and the
// template module back to its defaults.
let original = null;
try {
  await run();
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (original) {
      await core(port, 'core.setSettings', {
        module: 'core',
        patch: { theme: original.theme, showWelcome: original.showWelcome, showExperimental: original.showExperimental },
      });
    }
    await core(port, 'core.resetSettings', { module: 'template' });
  } catch {
    // the window is gone; nothing to put back through it
  }
}
