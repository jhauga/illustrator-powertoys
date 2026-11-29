// The settings form's rules, without the DOM: which entries show, how typed
// text becomes a value, and live apply (each field's change is sent as its
// own patch once typing has stopped for a moment, so a refused value never
// holds back another field's).

// Whether an entry's visibleWhen conditions hold: {"key": value} or
// {"key": [values]}, every key matching. Mirrors SettingsSchema::IsVisible.
export function isVisible(entry, values) {
  const when = entry && entry.visibleWhen;
  if (!when || typeof when !== "object") return true;
  return Object.entries(when).every(([key, wanted]) => {
    const value = values ? values[key] : undefined;
    return Array.isArray(wanted) ? wanted.some((w) => sameValue(w, value)) : sameValue(wanted, value);
  });
}

function sameValue(a, b) {
  return JSON.stringify(a) === JSON.stringify(b);
}

// The entries the form shows, split into the main list and "Advanced".
// Experimental entries need the core's showExperimental.
export function arrangeEntries(schema, { showExperimental = false } = {}) {
  const main = [];
  const advanced = [];
  for (const entry of schema || []) {
    if (!entry || typeof entry.key !== "string") continue;
    if (entry.experimental && !showExperimental) continue;
    (entry.advanced ? advanced : main).push(entry);
  }
  return { main, advanced };
}

// Typed text to the value sent. Text that is not a number is sent as is, so
// the core's own message ("must be a number") is the one shown.
export function parseNumber(text) {
  const trimmed = String(text).trim().replace(",", ".");
  if (/^[+-]?(\d+\.?\d*|\.\d+)$/.test(trimmed)) return Number(trimmed);
  return String(text);
}

export function formatNumber(value) {
  if (typeof value !== "number" || !Number.isFinite(value)) return value === undefined ? "" : String(value);
  return String(Math.round(value * 1e6) / 1e6);
}

// "#1a2b3c", "1A2B3C" and "#abc" become "#1A2B3C" / "#AABBCC"; anything else
// is sent as typed for the core to refuse.
export function normalizeHex(text) {
  const raw = String(text).trim().replace(/^#/, "");
  if (/^[0-9a-f]{6}$/i.test(raw)) return `#${raw.toUpperCase()}`;
  if (/^[0-9a-f]{3}$/i.test(raw)) return `#${raw.split("").map((c) => c + c).join("").toUpperCase()}`;
  return String(text).trim();
}

// List items as sent: trimmed, empty ones dropped.
export function cleanList(items) {
  return (items || []).map((item) => String(item).trim()).filter((item) => item.length > 0);
}

// The message for a field from a refused patch (a BridgeError: code,
// message, path, details [{path, message}]).
export function errorFor(key, error) {
  if (!error) return "";
  const details = Array.isArray(error.details) ? error.details : [];
  const match = details.find((d) => d && d.path === key);
  if (match && match.message) return match.message;
  if (error.path === key || !error.path) return error.message || "This value was not saved.";
  return "";
}

// Live apply. set(key, value) sends {key: value} once that key has had no
// change for delayMs; flush() sends every waiting change now. send(patch)
// returns a promise of the core's result. onResult(key, error, result) is
// called for each answer: error is null when the value was saved.
export function createPatcher({
  send,
  onResult = () => {},
  delayMs = 300,
  timers = {
    setTimeout: (fn, ms) => globalThis.setTimeout(fn, ms),
    clearTimeout: (id) => globalThis.clearTimeout(id),
  },
}) {
  const waiting = new Map(); // key -> { value, timer }
  let sending = 0;

  function sendNow(key) {
    const entry = waiting.get(key);
    if (!entry) return Promise.resolve();
    waiting.delete(key);
    timers.clearTimeout(entry.timer);
    sending += 1;
    return Promise.resolve()
      .then(() => send({ [key]: entry.value }))
      .then((result) => onResult(key, null, result), (error) => onResult(key, error, null))
      .finally(() => {
        sending -= 1;
      });
  }

  function set(key, value) {
    const old = waiting.get(key);
    if (old) timers.clearTimeout(old.timer);
    const timer = timers.setTimeout(() => {
      sendNow(key);
    }, delayMs);
    waiting.set(key, { value, timer });
  }

  // Sends at once: for controls with no typing (switches, radios, pickers).
  function setNow(key, value) {
    set(key, value);
    return sendNow(key);
  }

  function flush() {
    return Promise.all([...waiting.keys()].map((key) => sendNow(key)));
  }

  function cancel() {
    for (const { timer } of waiting.values()) timers.clearTimeout(timer);
    waiting.clear();
  }

  return {
    set,
    setNow,
    flush,
    cancel,
    get waiting() { return waiting.size; },
    get busy() { return waiting.size > 0 || sending > 0; },
  };
}

// {documents}/Snapshots with the documents folder put in, for the folder
// chooser's starting point.
export function expandFolder(value, documentsDir) {
  if (typeof value !== "string") return "";
  if (!documentsDir) return value.replace(/^\{documents\}[\\/]?/, "");
  const separator = documentsDir.includes("\\") ? "\\" : "/";
  return value.replace(/^\{documents\}/, documentsDir).replace(/[\\/]/g, separator);
}
