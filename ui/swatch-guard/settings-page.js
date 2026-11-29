// Swatch Guard's page below its settings: Clean Now's review of the front
// document, and the recent cleanups with Undo Last Cleanup. The window
// draws the page again on every change, so what it shows is kept here and
// fetched only when it may have changed.

import { clear, el } from "../shared/kit/components.js";

const view = {
  loaded: false,
  candidates: null, // { document, action, group, swatches: [{ name, kind, group }], review }
  history: [],
  unchecked: new Set(),
  message: "",
  busy: false,
  review: false, // bring the Clean Now list into view at the next draw
};
let current = null;
let currentApi = null;

const plural = (n, one, many) => `${n} ${n === 1 ? one : many}`;

// "Move 2 swatches into Swatch Guard" or "Remove 2 swatches".
export function actionLabel(action, group, count) {
  const what = plural(count, "swatch", "swatches");
  return action === "remove" ? `Remove ${what}` : `Move ${what} into ${group}`;
}

// One line of the history, in words.
export function describeCleanup(entry) {
  const swatches = Array.isArray(entry.swatches) ? entry.swatches : [];
  const count = plural(swatches.length, "swatch", "swatches") + (entry.automatic ? " a library item added" : "");
  const title = entry.action === "remove" ? `Removed ${count}` : `Moved ${count} into ${entry.group || "a group"}`;
  return {
    title: entry.automatic ? title : `${title} (Clean Now)`,
    detail: [entry.document, entry.time].filter(Boolean).join(", "),
    names: swatches.map((s) => s.name).join(", "),
    undone: Boolean(entry.undone),
  };
}

async function refresh() {
  if (!currentApi) return;
  try {
    const [candidates, history] = await Promise.all([
      currentApi.request("swatch-guard.candidates"),
      currentApi.request("swatch-guard.history"),
    ]);
    view.candidates = candidates;
    view.history = history.entries || [];
    view.unchecked.clear();
    view.loaded = true;
    if (candidates.review) view.review = true;
  } catch (error) {
    view.message = `Could not read the swatches: ${error.message || error}`;
  }
  draw();
  if (view.review && current) {
    // Clean Now… was chosen: its list, below the settings, comes into view.
    view.review = false;
    current.querySelector('[data-part="clean-now"]')?.scrollIntoView({ block: "start" });
  }
}

async function run(method, params, done) {
  view.busy = true;
  view.message = "";
  draw();
  try {
    view.message = done(await currentApi.request(method, params));
  } catch (error) {
    view.message = error.message || String(error);
  }
  view.busy = false;
  await refresh();
}

function cleanNowSection() {
  const c = view.candidates;
  const section = el("section", { class: "section", dataset: { part: "clean-now" } }, el("h2", {}, "Clean Now"));
  if (!c) {
    section.append(el("p", { class: "muted" }, "Reading the swatches…"));
    return section;
  }
  if (!c.document) {
    section.append(el("p", { class: "muted" }, "Open a document to look through its swatches."));
    return section;
  }
  if (!c.swatches.length) {
    section.append(el("p", { class: "muted" }, `Nothing in ${c.document} is named like a library's swatches.`));
  } else {
    section.append(el("p", { class: "muted" },
      `In ${c.document}, these are named like a CC Library's sections. Uncheck any you made on purpose.`));
    const list = el("ul", { class: "check-list" });
    for (const s of c.swatches) {
      const id = `sg-candidate-${list.childElementCount}`;
      const box = el("input", {
        type: "checkbox",
        id,
        checked: !view.unchecked.has(s.name),
        onchange: (event) => {
          if (event.target.checked) view.unchecked.delete(s.name);
          else view.unchecked.add(s.name);
          draw();
        },
      });
      list.append(el("li", {}, box, el("label", { for: id }, s.name, el("span", { class: "muted" }, ` ${s.kind}${s.group ? `, in ${s.group}` : ""}`))));
    }
    section.append(list);
  }
  const chosen = c.swatches.filter((s) => !view.unchecked.has(s.name)).map((s) => s.name);
  section.append(el("div", { class: "actions" },
    c.swatches.length
      ? el("button", {
        type: "button",
        class: "button primary",
        disabled: view.busy || chosen.length === 0,
        onclick: () => run("swatch-guard.clean", { names: chosen }, (r) => `Cleaned up ${plural(r.cleaned, "swatch", "swatches")}.`),
      }, actionLabel(c.action, c.group, chosen.length))
      : null,
    el("button", { type: "button", class: "button", disabled: view.busy, onclick: () => refresh() }, "Look again"),
    el("button", {
      type: "button",
      class: "button",
      disabled: view.busy,
      title: "Everything in the front document now counts as yours",
      onclick: () => run("swatch-guard.trust", {}, (r) => `${plural(r.known, "swatch is", "swatches are")} trusted now.`),
    }, "Trust current swatches")));
  return section;
}

function historySection() {
  const section = el("section", { class: "section", dataset: { part: "history" } }, el("h2", {}, "Recent cleanups"));
  if (!view.history.length) {
    section.append(el("p", { class: "muted" }, "None yet."));
    return section;
  }
  const list = el("ul", { class: "history-list" });
  for (const entry of view.history) {
    const d = describeCleanup(entry);
    list.append(el("li", { class: d.undone ? "undone" : "" },
      el("div", {}, d.title, d.undone ? el("span", { class: "muted" }, " (undone)") : null),
      el("div", { class: "muted" }, d.detail),
      el("div", { class: "muted" }, d.names)));
  }
  section.append(list, el("div", { class: "actions" },
    el("button", {
      type: "button",
      class: "button",
      disabled: view.busy,
      onclick: () => run("swatch-guard.undoLastCleanup", {}, (r) =>
        r.failed.length
          ? `Brought back ${r.restored}; could not bring back ${r.failed.join(", ")}.`
          : `Brought back ${plural(r.restored, "swatch", "swatches")} in ${r.document}.`),
    }, "Undo last cleanup")));
  return section;
}

function draw() {
  if (!current) return;
  clear(current).append(cleanNowSection(), historySection());
  if (view.message) current.append(el("p", { class: "muted", role: "status" }, view.message));
}

export function render(container, api) {
  current = container;
  currentApi = api;
  api.on("swatch-guard.changed", () => refresh());
  api.on("swatch-guard.review", () => {
    view.review = true;
    refresh();
  });
  api.on("core.documentChanged", () => refresh());
  draw();
  if (!view.loaded) refresh();
}
