// The first-run page: every module with its summary and its switch, so the
// ones that start off are easy to find.

import { el, statusDot, stateInfo, toggle } from "../../shared/kit/components.js";

// options: { modules, onToggle(module, next, button), onDone() }
export function renderWelcome({ modules, onToggle, onDone }) {
  const list = el("ul", { class: "welcome-list" });
  for (const m of modules) {
    const info = stateInfo(m.state);
    list.append(el("li", { class: "welcome-item card", dataset: { module: m.id } },
      el("div", { class: "welcome-text" },
        el("h2", {}, m.name),
        el("p", { class: "muted" }, m.summary),
        el("p", { class: "state-line" }, statusDot(m.state), el("span", {}, info.label))),
      toggle({ checked: m.enabled, label: `${m.name} on or off`, onchange: (next, button) => onToggle(m, next, button) })));
  }
  return [
    el("header", { class: "page-header" },
      el("div", { class: "titles" },
        el("h1", { tabindex: "-1" }, "Welcome to Illustrator PowerToys"),
        el("p", { class: "muted" }, "Each module fixes one inconvenience and has its own switch. Some start off because they change documents, write files or watch the mouse: switch on the ones you want."))),
    list,
    el("div", { class: "actions" },
      el("button", { type: "button", class: "button primary", onclick: () => onDone() }, "Done"),
      el("span", { class: "muted" }, "This page stays under Welcome in the list.")),
  ];
}
