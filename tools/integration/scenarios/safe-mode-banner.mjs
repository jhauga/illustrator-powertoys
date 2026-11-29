// launch: crash-sentinel
// window: settings
// In safe mode the settings window says so, and why, and offers to enable
// the modules again.

import { PORTS, page, scenario, waitFor } from '../lib/ui.mjs';

const port = PORTS.settings;
const t = scenario('safe-mode-banner');

try {
  t.check('the window connects to the core',
    await waitFor(port, `document.querySelector('#root.app') !== null`, { timeoutMs: 90000 }), 'no .app after 90 s');
  const banner = await page(port, `
    const b = document.querySelector('[data-banner="safe-mode"]');
    return b ? { text: b.textContent, button: b.querySelector('button') ? b.querySelector('button').textContent : '' } : null;`);
  t.check('the safe-mode banner is shown', banner !== null, banner);
  t.check('it gives the reason', banner && /last start did not finish/.test(banner.text), banner);
  t.check('it offers to enable the modules again', banner && banner.button === 'Enable modules again', banner);
  t.finish();
} catch (error) {
  t.fail(error);
}
