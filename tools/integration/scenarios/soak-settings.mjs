// window: settings
// With PowerToys Settings open, a script that adds, edits and closes
// documents for a few minutes: does Illustrator hang? (Earlier runs met a
// hang inside documents.add() now and then with the settings window open.)
// Only with IPT_SOAK=1; IPT_SOAK_MINUTES sets how long, 3 by default. A
// document stays open while the next is added, as Illustrator's scripting
// asks; a call that takes over 60 s counts as a hang.

import { PORTS, evaluate, page, scenario, waitFor } from '../lib/ui.mjs';

const port = PORTS.settings;
const t = scenario('soak-settings');
const minutes = Number(process.env.IPT_SOAK_MINUTES || 3);

const call = (body) => evaluate(port, `(async () => await new Promise((resolve) => window.__adobe_cep__.evalScript(${JSON.stringify(body)}, resolve)))()`,
  { timeoutMs: 60000 });

if (process.env.IPT_SOAK !== '1') {
  t.skip('a soak takes minutes: set IPT_SOAK=1 to run it');
} else {
  let rounds = 0;
  let slowest = 0;
  try {
    t.check('the settings window is open', await waitFor(port, 'document.readyState === "complete"', { timeoutMs: 90000 }), 'no page');
    await call('app.documents.add(DocumentColorSpace.RGB); "first"');
    const end = Date.now() + minutes * 60000;
    while (Date.now() < end) {
      const started = Date.now();
      const answer = await call(`(function () {
        var held = app.activeDocument;
        var d = app.documents.add(DocumentColorSpace.RGB);
        for (var i = 0; i < 20; i++) d.pathItems.rectangle(700 - i * 20, 50 + i * 10, 30, 30);
        d.layers.add().name = "Soak";
        d.pathItems[0].remove();
        held.close(SaveOptions.DONOTSAVECHANGES);
        return "round";
      })()`);
      slowest = Math.max(slowest, Date.now() - started);
      if (answer !== 'round') throw new Error(`a round answered ${answer}`);
      rounds += 1;
      // The settings window stays alive and answering between rounds.
      await page(port, 'return document.title;');
    }
    t.attach('soak', { minutes, rounds, slowestMs: slowest });
    t.check(`no hang in ${minutes} minutes of documents added, edited and closed`, rounds > 0, { rounds, slowest });
    t.finish();
  } catch (error) {
    t.attach('soak', { minutes, rounds, slowestMs: slowest });
    t.fail(error);
  } finally {
    try {
      await call('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"');
    } catch {
      // the runner closes what is left before it quits
    }
  }
}
