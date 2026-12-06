// The Power Rename sheet: it covers the panel while open, shows what each
// name becomes as you type, and hands the new names to the panel, which
// sends them to the core as one undo step. power-rename.js has the rules.

import { clear, el } from "../shared/kit/components.js";
import { FORMATS, planRename, renames, scopeRows } from "./power-rename.js";

const PREVIEW_ROWS = 200;

// box: the sheet's element. rows(): the rows the panel shows. selected():
// the selected rows' ids. submit(names, plan): renames them. closed():
// after it closes, for the focus.
export function createRenameSheet({ box, rows, selected, submit, closed }) {
  // Kept from one opening to the next, while the panel is open.
  const options = {
    find: "", replace: "", regex: false, matchAll: true, caseSensitive: false, format: "none",
    scope: "selected", layers: true, objects: true,
  };
  let plan = null;
  let ui = null;

  const isOpen = () => !box.hidden;

  function field(label, control) {
    return el("label", { class: "sheet-field" }, el("span", { class: "sheet-label" }, label), control);
  }

  function check(key, label) {
    const input = el("input", { type: "checkbox", checked: options[key] });
    input.addEventListener("change", () => {
      options[key] = input.checked;
      update();
    });
    return el("label", { class: "sheet-check" }, input, label);
  }

  function scopeRadio(value) {
    const input = el("input", { type: "radio", name: "power-rename-scope", value, checked: options.scope === value });
    input.addEventListener("change", () => {
      if (input.checked) options.scope = value;
      update();
    });
    const count = el("span", { class: "muted" });
    return { label: el("label", { class: "sheet-check" }, input, value === "selected" ? "Selected rows" : "All rows shown", " ", count), count };
  }

  function text(key, labelText, placeholder) {
    const input = el("input", { type: "text", class: "input", spellcheck: "false", placeholder, value: options[key] });
    input.value = options[key];
    input.addEventListener("input", () => {
      options[key] = input.value;
      update();
    });
    return { field: field(labelText, input), input };
  }

  function build() {
    const find = text("find", "Find", "Empty: the whole name");
    const replace = text("replace", "Replace with", "Layer ${}");
    const format = el("select", { class: "input select" },
      FORMATS.map((f) => el("option", { value: f.value, selected: f.value === options.format }, f.label)));
    format.addEventListener("change", () => {
      options.format = format.value;
      update();
    });
    const selectedRadio = scopeRadio("selected");
    const allRadio = scopeRadio("all");
    const error = el("p", { class: "sheet-error", role: "alert", hidden: true });
    const summary = el("p", { class: "sheet-summary", role: "status", "aria-live": "polite" });
    const list = el("ol", { class: "sheet-preview", "aria-label": "New names" });
    const cancel = el("button", { type: "button", class: "button", onclick: () => close() }, "Cancel");
    const go = el("button", { type: "button", class: "button primary", onclick: () => apply() }, "Rename");
    const panel = el("div", { class: "sheet-panel", role: "dialog", "aria-modal": "true", "aria-labelledby": "power-rename-title" },
      el("h2", { id: "power-rename-title", class: "sheet-title" }, "Power Rename"),
      find.field,
      replace.field,
      el("div", { class: "sheet-checks" },
        check("regex", "Regular expression"), check("matchAll", "Match all"), check("caseSensitive", "Case sensitive")),
      field("Case", format),
      el("fieldset", { class: "sheet-group" },
        el("legend", { class: "sheet-label" }, "Rename"),
        el("div", { class: "sheet-checks" }, selectedRadio.label, allRadio.label),
        el("div", { class: "sheet-checks" }, check("layers", "Layers"), check("objects", "Objects"))),
      el("p", { class: "sheet-hint muted" }, "${} numbers them: ${start=1,increment=1,padding=2}. With a regular expression, $1 is its first group."),
      error,
      summary,
      list,
      el("div", { class: "sheet-actions" }, cancel, go));
    panel.addEventListener("keydown", (event) => {
      event.stopPropagation(); // the panel's own keys stay out of it
      if (event.key === "Escape") {
        event.preventDefault();
        close();
      } else if (event.key === "Enter" && event.target.tagName === "INPUT" && event.target.type === "text") {
        event.preventDefault();
        apply();
      }
    });
    clear(box).append(panel);
    // A press on the sheet's margin or between its fields, such as the
    // core's click that gives the page the keyboard, leaves the focus in
    // the field it was in.
    box.onmousedown = (event) => {
      if (event.target === box || event.target === panel) event.preventDefault();
    };
    return {
      find: find.input, replace: replace.input, error, summary, list, go,
      selectedCount: selectedRadio.count, allCount: allRadio.count,
    };
  }

  function update() {
    if (!ui) return;
    const shown = rows();
    const sel = selected();
    const pick = (scope) => scopeRows(shown, { ...options, scope, selected: sel });
    ui.selectedCount.textContent = `(${pick("selected").length})`;
    ui.allCount.textContent = `(${pick("all").length})`;
    plan = planRename(pick(options.scope), options);
    clear(ui.list);
    ui.error.hidden = !plan.error;
    ui.error.textContent = plan.error || "";
    ui.find.setAttribute("aria-invalid", plan.error && plan.error.startsWith("Find") ? "true" : "false");
    ui.replace.setAttribute("aria-invalid", plan.error && plan.error.startsWith("Replace") ? "true" : "false");
    if (plan.error) {
      ui.summary.textContent = "";
      ui.go.disabled = true;
      return;
    }
    const { items, changes, problems } = plan;
    ui.summary.textContent = items.length === 0
      ? "No name changes."
      : `${changes} ${changes === 1 ? "name changes" : "names change"}${problems ? `; ${problems} cannot` : ""}.`;
    const frag = document.createDocumentFragment();
    for (const item of items.slice(0, PREVIEW_ROWS)) {
      frag.append(el("li", { class: `sheet-row${item.problem ? " is-problem" : ""}`, title: item.problem || null },
        el("span", { class: "sheet-from" }, item.from),
        el("span", { class: "sheet-arrow", "aria-label": "becomes" }, "→"),
        el("span", { class: "sheet-to" }, item.problem ? item.problem : item.to === "" ? "(its default name)" : item.to)));
    }
    if (items.length > PREVIEW_ROWS) frag.append(el("li", { class: "sheet-row muted" }, `and ${items.length - PREVIEW_ROWS} more`));
    ui.list.append(frag);
    ui.go.disabled = changes === 0;
  }

  function open() {
    if (!selected().size) options.scope = "all";
    else options.scope = "selected";
    ui = build();
    box.hidden = false;
    update();
    ui.find.focus();
    ui.find.select();
  }

  function close() {
    if (!isOpen()) return;
    box.hidden = true;
    clear(box);
    ui = null;
    plan = null;
    if (closed) closed();
  }

  function apply() {
    update(); // with the rows as they are now
    if (!plan || plan.error) return;
    const names = renames(plan);
    if (!names.length) return;
    const done = plan;
    close();
    submit(names, done);
  }

  return { open, close, update, isOpen };
}
