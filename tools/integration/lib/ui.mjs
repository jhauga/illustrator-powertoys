// Helpers for .mjs integration scenarios, which check a CEP window through
// its debug port (ui/.debug) while run.ps1 keeps Illustrator running. A
// scenario prints one JSON line, the same shape a .jsx scenario returns:
// { name, ok, checks: [{ label, ok, detail }], data }.

import { evaluate, screenshot } from '../cdp.mjs';

export const PORTS = Object.freeze({ settings: 8701, palette: 8704, layers: 8705 });

export const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

export function scenario(name) {
  const checks = [];
  const data = {};
  return {
    check(label, condition, detail) {
      checks.push({ label, ok: Boolean(condition), detail: condition ? undefined : JSON.stringify(detail ?? null) });
      return Boolean(condition);
    },
    attach(key, value) {
      data[key] = value;
    },
    skip(reason) {
      console.log(JSON.stringify({ name, ok: true, skipped: true, reason, checks: [] }));
    },
    finish() {
      const ok = checks.length > 0 && checks.every((c) => c.ok);
      console.log(JSON.stringify({ name, ok, checks, data }));
    },
    fail(error) {
      checks.push({ label: 'scenario ran', ok: false, detail: String(error && error.stack ? error.stack : error) });
      console.log(JSON.stringify({ name, ok: false, checks, data }));
    },
  };
}

// Waits for a window's page to answer on its port and for test(): an
// expression evaluated in the page, to be true.
export async function waitFor(port, test, { timeoutMs = 60000, everyMs = 500 } = {}) {
  const until = Date.now() + timeoutMs;
  let last = null;
  while (Date.now() < until) {
    try {
      if (await evaluate(port, test)) return true;
    } catch (error) {
      last = error;
    }
    await sleep(everyMs);
  }
  if (last) throw last;
  return false;
}

// Evaluates an async function body in the page: page(port, "return 1 + 1").
export function page(port, body) {
  return evaluate(port, `(async () => { ${body} })()`);
}

// A bridge client of the scenario's own inside the page, for reading what
// the core holds without going through the window's UI.
export function core(port, method, params = {}) {
  return page(port, `
    const { createClient } = await import('../shared/bridge/client.js');
    const { createCsxsTransport } = await import('../shared/bridge/transport-csxs.js');
    const client = createClient({ transport: createCsxsTransport(window.__adobe_cep__), client: 'integration-ui' });
    try {
      return await client.request(${JSON.stringify(method)}, ${JSON.stringify(params)});
    } finally {
      client.close();
    }`);
}

// Opens the Custom Layers Panel's row named `name` and waits for shown(),
// with no tree load for settleMs. A load closes every row (the panel loads
// the tree afresh after a document change, or a change too large to send
// row by row), so one that lands just after the click is met by clicking
// again. { opened, clicks, loads }: loads counts the panel's tree loads.
export async function openRow(port, name, shown, { timeoutMs = 10000, settleMs = 500 } = {}) {
  const end = Date.now() + timeoutMs;
  let clicks = 0;
  let loads = null;
  let quietSince = Date.now();
  while (Date.now() < end) {
    const now = await page(port, `
      const row = [...document.querySelectorAll('#rows .row')].find((r) => r.querySelector('.name')?.textContent === ${JSON.stringify(name)});
      const closed = !!row && row.getAttribute('aria-expanded') !== 'true';
      if (closed) row.querySelector('.caret').click();
      return { found: !!row, clicked: closed, loads: window.__iptLayers.loads };`);
    if (now.clicked) clicks++;
    if (now.loads !== loads) {
      loads = now.loads;
      quietSince = Date.now();
    }
    if (now.found && !now.clicked && Date.now() - quietSince >= settleMs && await shown()) return { opened: true, clicks, loads };
    await sleep(100);
  }
  return { opened: false, clicks, loads };
}

// Closes the window on that port (close-windows.mjs, after each scenario).
export async function closeWindow(port) {
  try {
    await page(port, `window.__adobe_cep__.closeExtension(); return true;`);
  } catch {
    // closing ends the page, so the answer may never come
  }
  await sleep(1000);
}

export { evaluate, screenshot };
