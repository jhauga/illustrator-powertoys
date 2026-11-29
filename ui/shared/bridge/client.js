// The one way UI code talks to the core. Request, await the result, listen
// for events; the transport underneath (CSXS events, script messages, and
// later UXP) never shows through.

import { makeRequest, parseMessage } from "./envelope.js";

export class BridgeError extends Error {
  constructor(code, message, path = "", details = null) {
    super(message);
    this.name = "BridgeError";
    this.code = code;
    this.path = path;
    this.details = details;
  }
}

// The core refuses a request larger than this (lib/Envelope.h).
export const MAX_REQUEST_BYTES = 4 * 1024 * 1024;

// UTF-8 bytes in a string, counted only when the length leaves doubt.
function overLimit(text, limit) {
  if (text.length * 3 <= limit) return false;
  if (text.length > limit) return true;
  return new TextEncoder().encode(text).length > limit;
}

// transport: { name, send(text), onMessage(handler), close(), pollEvents? }
// bulkTransport: optional; carries the methods named by setBulk (large
// answers, which the script transport moves faster than CSXS events).
// client: this window's name, echoed back by the core on every response.
export function createClient({
  transport,
  bulkTransport = null,
  client,
  timeoutMs = 5000,
  pollMs = 1000,
  maxRequestBytes = MAX_REQUEST_BYTES,
  // Called through globalThis: Chromium refuses a detached setTimeout.
  timers = {
    setTimeout: (fn, ms) => globalThis.setTimeout(fn, ms),
    clearTimeout: (id) => globalThis.clearTimeout(id),
    setInterval: (fn, ms) => globalThis.setInterval(fn, ms),
    clearInterval: (id) => globalThis.clearInterval(id),
  },
  random = Math.random,
}) {
  const pending = new Map();
  const listeners = new Map();
  const prefix = `${client}-${Math.floor(random() * 1e9).toString(36)}`;
  let seq = 0;
  let closed = false;
  let pollTimer = null;
  let lastEvent = 0;
  let bulk = new Set();

  function emit(topic, payload, envelope) {
    for (const key of [topic, "*"]) {
      for (const fn of listeners.get(key) || []) {
        try {
          fn(payload, envelope);
        } catch {
          // A listener's mistake must not stop the others.
        }
      }
    }
  }

  function receive(data) {
    const message = parseMessage(data);
    if (!message) return;
    if (message.kind === "event") {
      if (typeof message.seq === "number") {
        if (message.seq <= lastEvent) return; // already seen through another path
        lastEvent = message.seq;
      }
      emit(message.topic, message.payload, message);
      return;
    }
    if (message.client !== client) return; // another window's answer
    const waiting = pending.get(message.id);
    if (!waiting) return;
    pending.delete(message.id);
    timers.clearTimeout(waiting.timer);
    if (message.ok) {
      waiting.resolve(message.result);
    } else {
      const e = message.error || {};
      waiting.reject(new BridgeError(e.code || "error", e.message || "The core refused the request.", e.path || "", e.details || null));
    }
  }

  transport.onMessage(receive);
  if (bulkTransport) bulkTransport.onMessage(receive);

  function request(method, params = {}, options = {}) {
    if (closed) return Promise.reject(new BridgeError("closed", "The bridge is closed."));
    const id = `${prefix}-${++seq}`;
    const wait = options.timeoutMs ?? timeoutMs;
    const text = JSON.stringify(makeRequest(id, client, method, params));
    if (overLimit(text, maxRequestBytes)) {
      return Promise.reject(new BridgeError("invalid", `The request for ${method} is larger than 4 MB; send large data in pages.`));
    }
    const via = bulkTransport && bulk.has(method) ? bulkTransport : transport;
    return new Promise((resolve, reject) => {
      const timer = timers.setTimeout(() => {
        pending.delete(id);
        reject(new BridgeError("timeout", `The core did not answer ${method} within ${wait} ms.`));
      }, wait);
      pending.set(id, { resolve, reject, timer });
      try {
        via.send(text);
      } catch (error) {
        pending.delete(id);
        timers.clearTimeout(timer);
        reject(new BridgeError("transport", String(error && error.message ? error.message : error)));
      }
    });
  }

  function on(topic, fn) {
    if (!listeners.has(topic)) listeners.set(topic, new Set());
    listeners.get(topic).add(fn);
    return () => listeners.get(topic)?.delete(fn);
  }

  // A transport with no push channel gets events by asking for them.
  async function poll() {
    try {
      const result = await request("core.poll", { after: lastEvent });
      for (const event of result.events || []) receive(event);
    } catch {
      // The next poll tries again.
    }
  }
  if (transport.pollEvents) pollTimer = timers.setInterval(poll, pollMs);

  function close() {
    closed = true;
    if (pollTimer) timers.clearInterval(pollTimer);
    for (const [id, waiting] of pending) {
      timers.clearTimeout(waiting.timer);
      waiting.reject(new BridgeError("closed", "The bridge is closed."));
      pending.delete(id);
    }
    transport.close();
    if (bulkTransport) bulkTransport.close();
  }

  // The method names core.hello lists as bulk.
  function setBulk(methods) {
    bulk = new Set(Array.isArray(methods) ? methods : []);
  }

  return { request, on, close, setBulk, transport: transport.name, get pending() { return pending.size; } };
}
