// The Command Palette window: type, Up and Down, Enter runs, Esc closes.
// The core keeps the window loaded once it has opened, hides it after a
// run, Esc or a click elsewhere, and shows it again on the shortcut
// (command-palette.show); the list is asked for again each time, so the
// enabled state and labels are the current ones.

import { createClient } from "../shared/bridge/client.js";
import { createCsxsTransport } from "../shared/bridge/transport-csxs.js";
import { createScriptTransport } from "../shared/bridge/transport-script.js";
import { evalScript, nativeCep } from "../shared/cep.js";
import { clear, el } from "../shared/kit/components.js";
import { followHostTheme } from "../shared/kit/theme.js";
import { matchPositions, search } from "./fuzzy.js";

const native = nativeCep();
const input = document.getElementById("query");
const list = document.getElementById("results");
const notice = document.getElementById("notice");

const state = {
  client: null,
  theme: "followIllustrator",
  commands: [],
  recents: [],
  maxResults: 12,
  showShortcuts: true,
  results: [],
  selected: 0,
  running: false,
};

const theme = followHostTheme(native, document, () => state.theme);

function request(method, params = {}) {
  return state.client.request(method, params);
}

function say(text) {
  notice.hidden = !text;
  notice.textContent = text || "";
}

// --- The list ------------------------------------------------------------------

function highlighted(title, query) {
  const marks = new Set(matchPositions(query, title));
  if (!marks.size) return [title];
  const parts = [];
  for (let i = 0; i < title.length; i++) {
    const ch = title[i];
    parts.push(marks.has(i) ? el("mark", {}, ch) : ch);
  }
  return parts;
}

function row(result, index) {
  const c = result.command;
  const unavailable = c.enabled === false;
  return el("li", {
    role: "option",
    id: `result-${index}`,
    class: `result${index === state.selected ? " selected" : ""}${unavailable ? " unavailable" : ""}`,
    "aria-selected": index === state.selected ? "true" : "false",
    "aria-disabled": unavailable ? "true" : false,
    dataset: { id: c.id },
    onmousedown: (event) => {
      event.preventDefault(); // keep the focus in the box
      state.selected = index;
      runSelected();
    },
  },
  el("span", { class: "check", "aria-hidden": "true" }, c.checked ? "✓" : ""),
  el("span", { class: "title" }, highlighted(c.title, input.value)),
  el("span", { class: "path muted" }, c.path || ""),
  unavailable ? el("span", { class: "tag muted" }, "Unavailable") : null,
  state.showShortcuts && c.shortcut ? el("span", { class: "shortcut muted" }, c.shortcut) : null);
}

function draw() {
  state.results = search(state.commands, input.value, { recents: state.recents, max: state.maxResults });
  if (state.selected >= state.results.length) state.selected = Math.max(0, state.results.length - 1);
  clear(list);
  state.results.forEach((r, i) => list.append(row(r, i)));
  if (!state.results.length) {
    list.append(el("li", { class: "empty muted" }, input.value.trim() ? "No command matches." : "Type to find a command."));
  }
  input.setAttribute("aria-activedescendant", state.results.length ? `result-${state.selected}` : "");
  list.querySelector(".selected")?.scrollIntoView({ block: "nearest" });
}

async function load() {
  const data = await request("command-palette.commands");
  state.commands = data.commands || [];
  state.recents = data.recents || [];
  state.maxResults = data.maxResults || state.maxResults;
  state.showShortcuts = data.showShortcuts !== false;
  say(data.failure ? `Last time, ${title(data.failure.id)} did not run: ${data.failure.message}.` : "");
  draw();
}

function title(id) {
  const c = state.commands.find((x) => x.id === id);
  return c ? `"${c.title}"` : "a command";
}

// --- Running -------------------------------------------------------------------

async function runSelected() {
  const r = state.results[state.selected];
  if (!r || state.running) return;
  if (r.command.enabled === false) {
    say(`"${r.command.title}" is not available now.`);
    return;
  }
  state.running = true;
  try {
    const answer = await request("command-palette.run", { id: r.command.id });
    if (answer.how === "script") {
      // No command-manager entry (S2): Illustrator's own scripting runs it.
      await new Promise((resolve) => evalScript(native, `app.executeMenuCommand(${JSON.stringify(answer.key)})`, (result) => {
        if (result === "EvalScript error.") {
          request("command-palette.failed", { id: r.command.id, message: "Illustrator's scripting refused it" }).catch(() => {});
        }
        resolve();
      }));
    }
  } catch (error) {
    say(error.message || String(error));
  } finally {
    state.running = false;
  }
}

function hide() {
  request("command-palette.hide").catch(() => {});
}

// --- Showing -------------------------------------------------------------------

// Each show starts empty, with the list asked for again, and tells the core
// once its first frame is up (the time from the shortcut, S2).
async function shown() {
  focused = document.hasFocus();
  input.value = "";
  state.selected = 0;
  input.focus();
  try {
    await load();
  } catch (error) {
    say(`The command list did not load: ${error.message || error}`);
  }
  requestAnimationFrame(() => request("command-palette.shown").catch(() => {}));
}

input.addEventListener("input", () => {
  state.selected = 0;
  draw();
});

input.addEventListener("keydown", (event) => {
  const n = state.results.length;
  if (event.key === "ArrowDown" && n) {
    state.selected = (state.selected + 1) % n;
    draw();
  } else if (event.key === "ArrowUp" && n) {
    state.selected = (state.selected - 1 + n) % n;
    draw();
  } else if (event.key === "PageDown" && n) {
    state.selected = Math.min(n - 1, state.selected + 5);
    draw();
  } else if (event.key === "PageUp" && n) {
    state.selected = Math.max(0, state.selected - 5);
    draw();
  } else if (event.key === "Enter") {
    runSelected();
  } else if (event.key === "Escape") {
    hide();
  } else {
    return;
  }
  event.preventDefault();
});

// The box keeps the keyboard through clicks on the rest of the palette:
// on a row (which runs it) and on the frame, where the core clicks to give
// the page the keyboard when it shows the palette again.
document.addEventListener("mousedown", (event) => {
  if (event.target !== input) event.preventDefault();
});

// A click outside the palette puts it away, once it has had the keyboard:
// a window opened while Illustrator is not the front program never gets it.
let focused = false;
window.addEventListener("focus", () => {
  focused = true;
});
// CEP moves the focus about inside the window as it shows it, so only a
// blur the page has not got back a moment later is a click elsewhere.
window.addEventListener("blur", () => {
  if (focused && !state.running) {
    globalThis.setTimeout(() => {
      if (!document.hasFocus() && !state.running) hide();
    }, 200);
  }
  focused = false;
});

async function connect() {
  if (!native) {
    say("This window runs inside Illustrator: open it with Window > PowerToys > Command Palette.");
    return;
  }
  state.client = createClient({
    transport: createCsxsTransport(native),
    bulkTransport: createScriptTransport(native),
    client: "palette",
  });
  state.client.on("command-palette.show", () => shown());
  state.client.on("core.settingsChanged", (payload) => {
    if (payload && payload.module === "core") readTheme();
  });
  try {
    const hello = await state.client.request("core.hello", {}, { timeoutMs: 2000 });
    state.client.setBulk(hello.bulk);
    readTheme();
    await request("command-palette.ready");
    await shown();
  } catch (error) {
    say(`The PowerToys core is not answering (${error.code || error.message || "error"}).`);
  }
}

async function readTheme() {
  try {
    state.theme = (await request("core.getSettings", { module: "core" })).values.theme || "followIllustrator";
    theme.update();
  } catch {
    // keeps the theme it has
  }
}

connect();
