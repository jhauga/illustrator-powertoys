// Spike S3: round trips over the bridge. Loaded into the settings window by
// modules/spike-probes/drivers/S3-bench.ps1 through tools/integration/cdp.mjs:
//
//   import("../spikes/bench.js").then((m) => m.run({ transport: "csxs", sizes: [1024], count: 100 }))
//
// Each request echoes a payload through core.bench.echo (IPT_SPIKES builds),
// and each answer is checked against what was sent.

import { createClient } from "../shared/bridge/client.js";
import { createCsxsTransport } from "../shared/bridge/transport-csxs.js";
import { createScriptTransport } from "../shared/bridge/transport-script.js";
import { nativeCep } from "../shared/cep.js";

// Text of the given UTF-8 size, with characters that need escaping on the way
// (quotes, backslashes, line separators, astral characters) mixed in.
export function payloadOfBytes(bytes) {
  const unit = 'abc "q" \\ \u2028 \u00e9 \ud83d\ude00 xyz '; // 26 bytes in UTF-8
  const unitBytes = new TextEncoder().encode(unit).length;
  let text = unit.repeat(Math.floor(bytes / unitBytes));
  while (new TextEncoder().encode(text).length < bytes) text += "x";
  return text;
}

export function summarize(times) {
  const sorted = [...times].sort((a, b) => a - b);
  const at = (q) => sorted[Math.min(sorted.length - 1, Math.floor(q * sorted.length))];
  const sum = sorted.reduce((a, b) => a + b, 0);
  return {
    n: sorted.length,
    min: sorted[0],
    median: at(0.5),
    p95: at(0.95),
    p99: at(0.99),
    max: sorted[sorted.length - 1],
    mean: sorted.length ? sum / sorted.length : 0,
  };
}

const clients = new Map();

function clientFor(name, timeoutMs) {
  const key = `${name}:${timeoutMs}`;
  if (!clients.has(key)) {
    const native = nativeCep();
    const transport = name === "script" ? createScriptTransport(native) : createCsxsTransport(native);
    clients.set(key, createClient({ transport, client: `bench-${name}`, timeoutMs, pollMs: 60000 }));
  }
  return clients.get(key);
}

async function echo(client, payload) {
  const start = performance.now();
  const result = await client.request("core.bench.echo", { payload });
  const ms = performance.now() - start;
  return { ms, intact: result && result.payload === payload };
}

// Sequential round trips at each size.
async function sequential(client, sizes, count, counts) {
  const rows = [];
  for (const bytes of sizes) {
    const payload = payloadOfBytes(bytes);
    const n = (counts && counts[bytes]) || count;
    const times = [];
    let intact = 0;
    const errors = [];
    for (let i = 0; i < n; i++) {
      try {
        const r = await echo(client, payload);
        times.push(r.ms);
        if (r.intact) intact += 1;
      } catch (error) {
        errors.push(`${error.code || "error"}: ${error.message}`);
        if (errors.length > 5) break;
      }
    }
    rows.push({ bytes, count: n, intact, errors, ...summarize(times) });
  }
  return rows;
}

// Many requests in flight at once.
async function concurrent(client, bytes, count) {
  const payload = payloadOfBytes(bytes);
  const start = performance.now();
  const settled = await Promise.allSettled(Array.from({ length: count }, () => echo(client, payload)));
  const wall = performance.now() - start;
  const ok = settled.filter((s) => s.status === "fulfilled");
  return {
    bytes,
    count,
    fulfilled: ok.length,
    intact: ok.filter((s) => s.value.intact).length,
    rejected: settled.filter((s) => s.status === "rejected").map((s) => `${s.reason.code || "error"}: ${s.reason.message}`).slice(0, 5),
    wallMs: wall,
    ...summarize(ok.map((s) => s.value.ms)),
  };
}

// options: { transport: "csxs" | "script", sizes, count, counts: { [bytes]: n },
//            concurrent: n, concurrentBytes, timeoutMs }
export async function run(options = {}) {
  const transport = options.transport || "csxs";
  const client = clientFor(transport, options.timeoutMs || 30000);
  const out = { transport, startedAt: new Date().toISOString() };
  if (options.sizes) out.sequential = await sequential(client, options.sizes, options.count || 100, options.counts);
  if (options.concurrent) out.concurrent = await concurrent(client, options.concurrentBytes || 1024, options.concurrent);
  out.finishedAt = new Date().toISOString();
  return out;
}

// Any other bridge call, for the driver.
export function request(method, params = {}) {
  return clientFor("csxs", 30000).request(method, params);
}

// Starts a burst and returns at once, for a reload or close in the middle
// of it.
export function burst(count = 200, bytes = 65536) {
  const client = clientFor("csxs", 30000);
  const payload = payloadOfBytes(bytes);
  for (let i = 0; i < count; i++) client.request("core.bench.echo", { payload }).catch(() => {});
  return { started: count, bytes };
}
