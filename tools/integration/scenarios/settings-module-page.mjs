// window: settings
// A module's own part of its settings page (ui.settingsPage), driven
// through the window's debug port: Swatch Guard's Clean Now menu item opens
// the window on its page, the page draws its Clean Now and Recent cleanups
// parts below the form, and it asks the module over the bridge.

import { PORTS, core, page, scenario, waitFor } from '../lib/ui.mjs';

const port = PORTS.settings;
const t = scenario('settings-module-page');

let wasOn = false;
try {
  t.check('the window connects to the core',
    await waitFor(port, `document.querySelector('#root.app') !== null`, { timeoutMs: 90000 }), 'no .app after 90 s');
  const before = (await core(port, 'core.listModules')).modules.find((m) => m.id === 'swatch-guard');
  t.check('Swatch Guard names its own page', before && before.ui && before.ui.settingsPage === 'swatch-guard/settings-page.js',
    before && before.ui);
  wasOn = Boolean(before && before.enabled);
  await core(port, 'core.setEnabled', { module: 'swatch-guard', enabled: true });

  // Elsewhere first, so going to the page is the menu item's doing.
  await page(port, `document.querySelector('[data-nav="general"]').click(); return true;`);
  const ran = await core(port, 'test.runMenu', { id: 'swatch-guard.clean-now' });
  t.check('the Clean Now menu item runs', ran.ran === true, ran);
  t.check('and the window goes to Swatch Guard\'s page',
    await waitFor(port, `document.getElementById('page')?.dataset.page === 'swatch-guard'`, { timeoutMs: 10000, everyMs: 200 }),
    await page(port, `return document.getElementById('page')?.dataset.page;`));

  const drawn = await waitFor(port,
    `!!document.querySelector('[data-custom-page="swatch-guard"] [data-part="clean-now"]') &&
     !!document.querySelector('[data-custom-page="swatch-guard"] [data-part="history"]') &&
     !document.querySelector('[data-custom-page="swatch-guard"]').textContent.includes('Reading the swatches')`,
    { timeoutMs: 10000, everyMs: 200 });
  const text = await page(port, `return document.querySelector('[data-custom-page="swatch-guard"]')?.textContent || '';`);
  t.check('the page draws Clean Now and Recent cleanups below the form', drawn && /Clean Now/.test(text) && /Recent cleanups/.test(text), text);
  t.check('with what the module answered', /Open a document|named like a library|In .+, these are named/.test(text), text);
  const below = await page(port, `
    const form = document.querySelector('#page .form');
    const own = document.querySelector('[data-custom-page="swatch-guard"]');
    return !!form && !!own && (form.compareDocumentPosition(own) & Node.DOCUMENT_POSITION_FOLLOWING) !== 0;`);
  t.check('it sits below the settings form', below === true, below);
  t.finish();
} catch (error) {
  t.fail(error);
} finally {
  try {
    if (!wasOn) await core(port, 'core.setEnabled', { module: 'swatch-guard', enabled: false });
  } catch {
    // the window is gone; nothing to put back through it
  }
}
