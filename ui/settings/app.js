// PowerToys Settings: the module list, each module's page with its form,
// General, Welcome and About. Changes apply as they are made.

import { createClient } from "../shared/bridge/client.js";
import { createCsxsTransport } from "../shared/bridge/transport-csxs.js";
import { createScriptTransport } from "../shared/bridge/transport-script.js";
import { keepKeys, nativeCep, openInBrowser, tabKeys } from "../shared/cep.js";
import { clear, el, stateInfo, statusDot, toggle } from "../shared/kit/components.js";
import { followHostTheme } from "../shared/kit/theme.js";
import { docsUrl } from "../shared/links.js";
import { createPageApi, createPageLoader, pagePath } from "./custom-page.js";
import { createPatcher, errorFor } from "./form-state.js";
import { renderAbout } from "./pages/about.js";
import { renderWelcome } from "./pages/welcome.js";
import { renderForm } from "./schema-form.js";

const native = nativeCep();
keepKeys(native, tabKeys());
const root = document.getElementById("root");
const state = {
  client: null,
  hello: null,
  info: null,
  modules: [],
  core: null, // { values, defaults, schema } for the core
  values: new Map(), // module id -> { values, defaults, schema }
  errors: new Map(), // module id -> { key: message }
  patchers: new Map(),
  form: null, // the form on the page: { module, setError }
  selected: "general",
  disposePage: null, // ends the event subscriptions of a module's own page
};
const pages = createPageLoader();

const theme = followHostTheme(native, document, () => state.core?.values?.theme ?? "followIllustrator");

function request(method, params = {}, options = {}) {
  return state.client.request(method, params, options);
}

function report(error, where) {
  if (!state.client) return;
  request("core.log", { level: "error", source: "settings", message: `${where}: ${error && error.message ? error.message : error}` })
    .catch(() => {});
}

// --- Connection -------------------------------------------------------------

function showMessage(text) {
  root.className = "centered";
  clear(root).append(el("p", { class: "muted" }, text));
}

function showDisconnected(text) {
  root.className = "centered";
  clear(root).append(
    el("h1", {}, "The PowerToys core is not answering"),
    el("p", { class: "muted" }, text),
    native ? el("button", { type: "button", class: "button primary", onclick: () => connect() }, "Try again") : null,
  );
}

async function connect() {
  if (!native) {
    showDisconnected("This window runs inside Illustrator: open it from Edit > Preferences > PowerToys Settings….");
    return;
  }
  showMessage("Connecting to the PowerToys core…");
  if (!state.client) {
    state.client = createClient({
      transport: createCsxsTransport(native),
      bulkTransport: createScriptTransport(native),
      client: "settings",
    });
    state.client.on("core.moduleStateChanged", () => refreshModules());
    state.client.on("core.settingsChanged", (payload) => refreshValues(payload && payload.module));
    state.client.on("core.showPage", (payload) => {
      if (payload && isPage(payload.page)) select(payload.page);
    });
  }
  try {
    state.hello = await request("core.hello", {}, { timeoutMs: 2000 });
    state.client.setBulk(state.hello.bulk);
    const [info, list, core] = await Promise.all([
      request("core.getInfo"),
      request("core.listModules"),
      request("core.getSettings", { module: "core" }),
    ]);
    state.info = info;
    state.modules = sortModules(list.modules);
    state.core = core;
    if (core.values.showWelcome) state.selected = "welcome";
    if (isPage(state.hello.openPage)) state.selected = state.hello.openPage; // asked for by a module, as by Clean Now
    theme.update();
    render();
  } catch (error) {
    showDisconnected(`It did not answer within 2 seconds (${error.code || "error"}). Check that the plug-in is installed, then try again.`);
  }
}

function isPage(id) {
  return id === "general" || state.modules.some((m) => m.id === id);
}

function sortModules(modules) {
  return [...modules].sort((a, b) => a.name.localeCompare(b.name));
}

async function refreshModules() {
  try {
    state.modules = sortModules((await request("core.listModules")).modules);
    render();
  } catch (error) {
    report(error, "refreshing the module list");
  }
}

// A change from elsewhere (another window, the file edited by hand). Our own
// changes come back in the patch's answer, so they are skipped here.
async function refreshValues(module) {
  if (!module) return;
  const patcher = state.patchers.get(module);
  if (patcher && patcher.busy) return;
  try {
    const fresh = await request("core.getSettings", { module });
    const cached = module === "core" ? state.core : state.values.get(module);
    if (cached && JSON.stringify(cached.values) === JSON.stringify(fresh.values)) return;
    if (module === "core") {
      state.core = fresh;
      theme.update();
    } else {
      state.values.set(module, fresh);
    }
    render();
  } catch (error) {
    report(error, `reading ${module} settings`);
  }
}

// --- Live apply ---------------------------------------------------------------

function errorsOf(module) {
  if (!state.errors.has(module)) state.errors.set(module, {});
  return state.errors.get(module);
}

function patcherFor(module) {
  if (!state.patchers.has(module)) {
    state.patchers.set(module, createPatcher({
      send: (patch) => request("core.setSettings", { module, patch }),
      onResult: (key, error, result) => {
        const errors = errorsOf(module);
        if (error) {
          errors[key] = errorFor(key, error) || error.message;
        } else {
          delete errors[key];
          savedValues(module, result.values);
        }
        if (state.form && state.form.module === module) state.form.setError(key, errors[key] || "");
        if (!error && module === "core" && key === "showExperimental") render();
      },
    }));
  }
  return state.patchers.get(module);
}

function savedValues(module, values) {
  if (!values) return;
  if (module === "core") {
    state.core = { ...state.core, values };
    theme.update();
  } else if (state.values.has(module)) {
    state.values.set(module, { ...state.values.get(module), values });
  }
}

function formFor(module, schema, values) {
  const form = renderForm({
    schema,
    values,
    platform: state.info?.platform,
    showExperimental: Boolean(state.core?.values?.showExperimental),
    documentsDir: state.info?.paths?.documentsDir,
    idPrefix: `f-${module}`,
    onChange: (key, value, { now }) => {
      const patcher = patcherFor(module);
      if (now) patcher.setNow(key, value);
      else patcher.set(key, value);
    },
  });
  state.form = { module, setError: form.setError };
  for (const [key, message] of Object.entries(errorsOf(module))) form.setError(key, message);
  return form.element;
}

async function resetModule(module) {
  try {
    patcherFor(module).cancel();
    const result = await request("core.resetSettings", { module });
    state.errors.set(module, {});
    savedValues(module, result.values);
    render();
  } catch (error) {
    report(error, `resetting ${module}`);
  }
}

// --- Layout -----------------------------------------------------------------

// Re-rendering keeps the focused control and its caret where they were.
function render() {
  root.className = "app";
  const active = document.activeElement;
  const nav = active && active.dataset ? active.dataset.nav : null;
  const id = active && active.id ? active.id : null;
  const caret = active && typeof active.selectionStart === "number" ? [active.selectionStart, active.selectionEnd] : null;
  state.form = null;
  if (state.disposePage) {
    state.disposePage();
    state.disposePage = null;
  }
  clear(root).append(renderSidebar(), renderPage());
  const target = nav ? root.querySelector(`[data-nav="${CSS.escape(nav)}"]`) : id ? document.getElementById(id) : null;
  if (target) {
    target.focus();
    if (caret && typeof target.setSelectionRange === "function") {
      try {
        target.setSelectionRange(caret[0], caret[1]);
      } catch {
        // not a text box
      }
    }
  }
}

function navButton(id, children, label) {
  return el("button", {
    type: "button",
    class: "nav-item",
    dataset: { nav: id },
    "aria-current": state.selected === id ? "page" : false,
    "aria-label": label,
    onclick: () => select(id),
  }, children);
}

function select(id) {
  for (const patcher of state.patchers.values()) patcher.flush();
  state.selected = id;
  render();
  root.querySelector(".page h1")?.focus();
}

function renderSidebar() {
  const nav = el("nav", { class: "sidebar", "aria-label": "Settings pages" });
  nav.append(navButton("welcome", [el("span", { class: "name" }, "Welcome")]));
  nav.append(navButton("general", [el("span", { class: "name" }, "General")]));
  nav.append(el("div", { class: "sidebar-heading", id: "modules-heading" }, "Modules"));
  const list = el("div", { role: "list", "aria-labelledby": "modules-heading" });
  for (const m of state.modules) {
    const info = stateInfo(m.state);
    list.append(el("div", { role: "listitem" },
      navButton(m.id, [statusDot(m.state), el("span", { class: "name" }, m.name)], `${m.name}, ${info.label}`)));
  }
  nav.append(list, navButton("about", [el("span", { class: "name" }, "About")]));
  return nav;
}

function renderPage() {
  const page = el("main", { class: "page", id: "page", dataset: { page: state.selected } });
  if (state.hello && state.hello.safeMode) page.append(renderSafeModeBanner());
  if (state.selected === "welcome") page.append(...renderWelcome({ modules: state.modules, onToggle: switchModule, onDone: finishWelcome }));
  else if (state.selected === "about") {
    page.append(...renderAbout({ info: state.info, openPath: (kind) => request("core.openPath", { kind }).catch((error) => report(error, `opening ${kind}`)) }));
  } else {
    const module = state.modules.find((m) => m.id === state.selected);
    if (module) page.append(...renderModule(module));
    else page.append(...renderGeneral());
  }
  return page;
}

function renderSafeModeBanner() {
  const reasons = {
    crash: "the last start did not finish",
    file: "the safe-mode file is in the settings folder",
    environment: "IPT_SAFE_MODE is set",
  };
  const why = reasons[state.hello.safeModeReason] || "it was asked to";
  return el("div", { class: "banner warning", role: "status", dataset: { banner: "safe-mode" } },
    el("span", { class: "grow" }, `PowerToys started in safe mode because ${why}. No module is on.`),
    el("button", {
      type: "button",
      class: "button",
      onclick: async () => {
        try {
          await request("core.leaveSafeMode");
          state.hello = await request("core.hello");
          await refreshModules();
        } catch (error) {
          report(error, "leaving safe mode");
        }
      },
    }, "Enable modules again"));
}

async function switchModule(module, next, button) {
  if (button) button.disabled = true;
  try {
    await request("core.setEnabled", { module: module.id, enabled: next });
  } catch (error) {
    report(error, `switching ${module.id}`);
  }
  await refreshModules();
}

async function finishWelcome() {
  try {
    const result = await request("core.setSettings", { module: "core", patch: { showWelcome: false } });
    savedValues("core", result.values);
  } catch (error) {
    report(error, "closing the welcome page");
  }
  select("general");
}

// --- Pages ------------------------------------------------------------------

function header(title, subtitle, extra) {
  return el("header", { class: "page-header" },
    el("div", { class: "titles" }, el("h1", { tabindex: "-1" }, title), subtitle ? el("p", { class: "muted" }, subtitle) : null),
    extra || null);
}

function renderGeneral() {
  const core = state.core || { values: {}, schema: [] };
  return [
    header("General", "How PowerToys itself behaves."),
    el("section", { class: "section" }, el("h2", {}, "Settings"), formFor("core", core.schema, core.values)),
    el("div", { class: "actions" },
      el("button", { type: "button", class: "button", onclick: () => resetModule("core") }, "Reset to defaults")),
  ];
}

// What the person can do about a module that is not running.
function stateBanner(module) {
  if (module.state === "failed") {
    // It failed as Illustrator started; the core runs it again only after a restart.
    const message = module.status && module.status.message ? module.status.message : "It could not start.";
    return el("div", { class: "banner error", role: "status", dataset: { banner: "failed" } },
      el("span", { class: "grow" }, `${message.replace(/\.?$/, ".")} Restart Illustrator to try again; the log has the reason.`));
  }
  if (module.state === "suspended") {
    const message = module.status && module.status.message ? module.status.message : "It stopped after errors.";
    return el("div", { class: "banner error", role: "status", dataset: { banner: module.state } },
      el("span", { class: "grow" }, message),
      el("button", { type: "button", class: "button", onclick: () => switchModule(module, true) }, "Try again"));
  }
  if (module.state === "gated") {
    const host = state.info?.hostVersion || "this Illustrator";
    return el("div", { class: "banner warning", role: "status", dataset: { banner: "gated" } },
      el("span", { class: "grow" }, `${module.name} uses techniques Illustrator does not document, and it has not been tested with Illustrator ${host}. It waits for your OK.`),
      el("button", {
        type: "button",
        class: "button",
        onclick: async () => {
          try {
            await request("core.confirmHost", { module: module.id });
          } catch (error) {
            report(error, `confirming ${module.id}`);
          }
          await refreshModules();
        },
      }, "Turn it on anyway"));
  }
  if (module.status && module.status.message) {
    const tone = module.status.level === "error" ? "error" : module.status.level === "warning" ? "warning" : "";
    return el("div", { class: `banner ${tone}`, role: "status", dataset: { banner: "status" } }, el("span", { class: "grow" }, module.status.message));
  }
  return null;
}

function renderModule(module) {
  const info = stateInfo(module.state);
  const switchControl = toggle({
    checked: module.enabled,
    label: `${module.name} on or off`,
    onchange: (next, button) => switchModule(module, next, button),
  });
  const parts = [
    header(module.name, module.summary, switchControl),
    el("div", { class: "state-line", role: "status" }, statusDot(module.state), el("span", {}, info.label)),
  ];
  const banner = stateBanner(module);
  if (banner) parts.push(banner);

  const cached = state.values.get(module.id);
  if (cached) {
    parts.push(el("section", { class: "section" }, el("h2", {}, "Settings"), formFor(module.id, module.schema, cached.values)));
    parts.push(el("div", { class: "actions" },
      el("button", { type: "button", class: "button", onclick: () => resetModule(module.id) }, "Reset to defaults"),
      module.docs ? el("button", { type: "button", class: "button", onclick: () => openInBrowser(docsUrl(module.docs)) }, "Open docs") : null));
    const path = pagePath(module);
    if (path) parts.push(customPage(module, path, cached.values));
  } else {
    parts.push(el("p", { class: "muted" }, "Loading settings…"));
    request("core.getSettings", { module: module.id })
      .then((result) => {
        state.values.set(module.id, result);
        if (state.selected === module.id) render();
      })
      .catch((error) => report(error, `reading ${module.id} settings`));
  }
  return parts;
}

// The module's own page, drawn into a container of its own.
function customPage(module, path, values) {
  const container = el("div", { class: "custom-page", dataset: { customPage: module.id } });
  const { api, dispose } = createPageApi({
    module: module.id,
    request: (method, params) => request(method, params),
    on: (topic, fn) => state.client.on(topic, fn),
    values,
  });
  state.disposePage = dispose;
  pages.load(path)
    .then((page) => page.render(container, api))
    .catch((error) => {
      container.append(el("p", { class: "muted" }, "This module's own page did not load."));
      report(error, `loading ${path}`);
    });
  return container;
}

connect();
