// The settings form generated from a module's schema (module.json
// "settings"), one control per type. Every change goes to onChange(key,
// value, { now }); now is true for controls with no typing, which apply at
// once, and false for text, which the caller sends after a pause.

import { chooseFolder } from "../shared/cep.js";
import { el, toggle } from "../shared/kit/components.js";
import { createKeyCapture, formatCombo } from "../shared/keys.js";
import { arrangeEntries, cleanList, expandFolder, formatNumber, isVisible, normalizeHex, parseNumber } from "./form-state.js";

const BUILDERS = {
  boolean: booleanControl,
  integer: numberControl,
  number: numberControl,
  enum: enumControl,
  string: stringControl,
  stringList: listControl,
  path: pathControl,
  keyCombo: keyComboControl,
  color: colorControl,
};

// options: { schema, values, platform, showExperimental, documentsDir, onChange, idPrefix }
// Returns { element, setError(key, message), values }.
export function renderForm(options) {
  const { schema, values = {}, showExperimental = false, idPrefix = "f" } = options;
  const current = { ...values };
  const rows = new Map();
  const { main, advanced } = arrangeEntries(schema, { showExperimental });

  const change = (key, value, now) => {
    current[key] = value;
    refreshVisibility();
    if (options.onChange) options.onChange(key, value, { now });
  };

  const field = (entry) => {
    const id = `${idPrefix}-${entry.key}`;
    const build = BUILDERS[entry.type];
    const row = el("div", { class: "field", dataset: { key: entry.key, type: entry.type || "" } });
    const help = entry.help ? el("p", { class: "field-help", id: `${id}-help` }, entry.help) : null;
    const error = el("p", { class: "field-error", id: `${id}-error`, role: "alert", hidden: true });
    const context = {
      id,
      entry,
      value: current[entry.key],
      platform: options.platform,
      documentsDir: options.documentsDir,
      describedBy: [help ? `${id}-help` : "", `${id}-error`].filter(Boolean).join(" "),
      change: (value, now = false) => change(entry.key, value, now),
    };
    const control = build ? build(context) : el("span", { class: "muted" }, `This setting's type (${entry.type}) is not shown here.`);
    const label = entry.label || entry.key;
    const heading = entry.type === "enum" && entry.control !== "select"
      ? el("span", { class: "field-label", id: `${id}-label` }, label)
      : el("label", { class: "field-label", id: `${id}-label`, for: id }, label);
    if (entry.experimental) heading.append(el("span", { class: "tag" }, "Experimental"));
    row.append(el("div", { class: "field-text" }, heading, help), el("div", { class: "field-control" }, control), error);
    rows.set(entry.key, { row, error, entry });
    return row;
  };

  const form = el("form", { class: "form", novalidate: true, onsubmit: (event) => event.preventDefault() });
  for (const entry of main) form.append(field(entry));
  if (advanced.length) {
    const details = el("details", { class: "advanced" }, el("summary", {}, "Advanced"));
    for (const entry of advanced) details.append(field(entry));
    form.append(details);
  }
  if (!main.length && !advanced.length) form.append(el("p", { class: "muted" }, "This module has no settings."));

  function refreshVisibility() {
    for (const { row, entry } of rows.values()) row.hidden = !isVisible(entry, current);
  }
  refreshVisibility();

  function setError(key, message) {
    const item = rows.get(key);
    if (!item) return;
    item.error.textContent = message || "";
    item.error.hidden = !message;
    item.row.classList.toggle("invalid", Boolean(message));
    for (const input of item.row.querySelectorAll("input, select")) {
      if (message) input.setAttribute("aria-invalid", "true");
      else input.removeAttribute("aria-invalid");
    }
  }

  return { element: form, setError, values: current };
}

// --- Controls ---------------------------------------------------------------

function booleanControl({ id, entry, value, change }) {
  const control = toggle({ checked: value === true, label: entry.label || entry.key, onchange: (next) => change(next, true) });
  control.id = id;
  return control;
}

function numberControl({ id, entry, value, change, describedBy }) {
  const box = el("input", {
    type: "text",
    class: "input number",
    id,
    inputmode: entry.type === "integer" ? "numeric" : "decimal",
    value: formatNumber(value),
    "aria-describedby": describedBy,
  });
  const parts = [];
  const hasRange = typeof entry.min === "number" && typeof entry.max === "number";
  let range = null;
  if (hasRange) {
    range = el("input", {
      type: "range",
      class: "range",
      min: entry.min,
      max: entry.max,
      step: entry.step || (entry.type === "integer" ? 1 : "any"),
      value: typeof value === "number" ? value : entry.min,
      "aria-labelledby": `${id}-label`,
      tabindex: "-1", // the number box is the keyboard path; the slider is for the pointer
    });
    range.addEventListener("input", () => {
      box.value = formatNumber(Number(range.value));
      change(Number(range.value));
    });
    parts.push(range);
  }
  box.addEventListener("input", () => {
    const parsed = parseNumber(box.value);
    if (range && typeof parsed === "number") range.value = String(parsed);
    change(parsed);
  });
  parts.push(box);
  if (entry.unit) parts.push(el("span", { class: "unit" }, entry.unit));
  return el("div", { class: "number-control" }, parts);
}

function enumControl({ id, entry, value, change, describedBy }) {
  const options = entry.options || [];
  if (entry.control === "select") {
    const select = el("select", { class: "input select", id, "aria-describedby": describedBy });
    options.forEach((option, index) => {
      const node = el("option", { value: String(index) }, option.label || String(option.value));
      if (JSON.stringify(option.value) === JSON.stringify(value)) node.selected = true;
      select.append(node);
    });
    select.addEventListener("change", () => change(options[Number(select.value)].value, true));
    return select;
  }
  const group = el("div", { class: "radios", role: "radiogroup", id, "aria-labelledby": `${id}-label`, "aria-describedby": describedBy });
  options.forEach((option, index) => {
    const input = el("input", { type: "radio", name: id, id: `${id}-${index}`, value: String(index) });
    if (JSON.stringify(option.value) === JSON.stringify(value)) input.checked = true;
    input.addEventListener("change", () => {
      if (input.checked) change(option.value, true);
    });
    group.append(el("label", { class: "radio", for: `${id}-${index}` }, input, el("span", {}, option.label || String(option.value))));
  });
  return group;
}

function stringControl({ id, entry, value, change, describedBy }) {
  const input = el("input", {
    type: "text",
    class: "input",
    id,
    value: typeof value === "string" ? value : "",
    maxlength: typeof entry.maxLength === "number" ? entry.maxLength : null,
    spellcheck: "false",
    "aria-describedby": describedBy,
  });
  input.addEventListener("input", () => change(input.value));
  return input;
}

function listControl({ id, entry, value, change, describedBy }) {
  const items = Array.isArray(value) ? [...value] : [];
  const list = el("ul", { class: "list-editor", id, "aria-labelledby": `${id}-label`, "aria-describedby": describedBy });
  const label = entry.label || entry.key;
  const send = (now) => change(cleanList([...list.querySelectorAll("input")].map((input) => input.value)), now);
  const max = typeof entry.maxItems === "number" ? entry.maxItems : Infinity;
  const add = el("button", { type: "button", class: "button", onclick: () => {
    const row = item("");
    list.append(row);
    row.querySelector("input").focus();
    updateAdd();
  } }, "Add");
  const updateAdd = () => {
    add.disabled = list.children.length >= max;
  };

  function item(text) {
    const input = el("input", { type: "text", class: "input", value: text, spellcheck: "false", "aria-label": `${label}, item` });
    input.addEventListener("input", () => send(false));
    const remove = el("button", { type: "button", class: "button quiet", "aria-label": `Remove ${text || "this item"}` }, "Remove");
    const row = el("li", {}, input, remove);
    remove.addEventListener("click", () => {
      const next = row.nextElementSibling || row.previousElementSibling;
      row.remove();
      send(true);
      updateAdd();
      (next ? next.querySelector("input") : add).focus();
    });
    return row;
  }

  for (const text of items) list.append(item(text));
  updateAdd();
  return el("div", { class: "list-control" }, list, add);
}

function pathControl({ id, entry, value, change, describedBy, documentsDir }) {
  const input = el("input", {
    type: "text",
    class: "input mono",
    id,
    value: typeof value === "string" ? value : "",
    spellcheck: "false",
    "aria-describedby": describedBy,
  });
  input.addEventListener("input", () => change(input.value));
  const choose = el("button", { type: "button", class: "button", onclick: () => {
    const picked = chooseFolder(`Choose a folder for ${entry.label || entry.key}`, expandFolder(input.value, documentsDir));
    if (!picked) return;
    input.value = picked;
    change(picked, true);
  } }, "Choose…");
  return el("div", { class: "path-control" }, input, choose);
}

function keyComboControl({ id, entry, value, change, describedBy, platform }) {
  let stored = Array.isArray(value) ? [...value] : [];
  const capture = createKeyCapture({ platform, modifiersOnly: entry.modifiersOnly === true, requireKey: entry.requireKey === true });
  const hint = el("span", { class: "key-hint", "aria-live": "polite" });
  // A text box, so CEP hands its keys to the window rather than to Illustrator.
  const box = el("input", {
    type: "text",
    class: "input key-capture",
    id,
    autocomplete: "off",
    spellcheck: "false",
    "aria-describedby": [describedBy, `${id}-hint`].join(" "),
  });
  hint.id = `${id}-hint`;
  const show = (keys) => {
    box.value = keys.length ? formatCombo(keys, platform) : "";
    box.placeholder = "None";
  };
  show(stored);

  box.addEventListener("focus", () => {
    capture.reset();
    box.value = "";
    box.placeholder = "Press keys…";
    hint.textContent = entry.modifiersOnly ? "Hold the modifier keys, then let go" : "Press the keys, then let go. Backspace clears";
  });
  box.addEventListener("blur", () => {
    capture.reset();
    hint.textContent = "";
    show(stored);
  });
  const handle = (outcome) => {
    if (outcome.message) hint.textContent = outcome.message;
    if (outcome.action === "commit") {
      stored = outcome.keys;
      change(stored, true);
      box.blur();
      return;
    }
    if (outcome.action === "clear") {
      stored = [];
      change(stored, true);
      box.blur();
      return;
    }
    if (outcome.action === "cancel") {
      box.blur();
      return;
    }
    box.value = outcome.keys.length ? formatCombo(outcome.keys, platform) : "";
  };
  box.addEventListener("keydown", (event) => {
    if (event.key === "Tab" && !event.ctrlKey && !event.altKey && !event.metaKey) return; // keep Tab for moving on
    event.preventDefault();
    event.stopPropagation();
    handle(capture.keydown(event));
  });
  box.addEventListener("keyup", (event) => {
    if (event.key === "Tab") return;
    event.preventDefault();
    handle(capture.keyup(event));
  });
  box.addEventListener("input", () => show(capture.keys)); // nothing typed ever stays

  const parts = [box];
  if (!entry.modifiersOnly) {
    parts.push(el("button", { type: "button", class: "button quiet", onclick: () => {
      stored = [];
      show(stored);
      change(stored, true);
    } }, "Clear"));
  }
  return el("div", { class: "key-control" }, el("div", { class: "key-row" }, parts), hint);
}

function colorControl({ id, entry, value, change, describedBy }) {
  const hex = typeof value === "string" ? normalizeHex(value) : "#000000";
  const swatch = el("input", { type: "color", class: "swatch", value: /^#[0-9A-F]{6}$/.test(hex) ? hex.toLowerCase() : "#000000",
    "aria-label": `${entry.label || entry.key}, color picker`, tabindex: "-1" });
  const box = el("input", { type: "text", class: "input mono hex", id, value: hex, maxlength: 7, spellcheck: "false",
    "aria-describedby": describedBy });
  swatch.addEventListener("input", () => {
    box.value = swatch.value.toUpperCase();
    change(box.value);
  });
  box.addEventListener("input", () => {
    const next = normalizeHex(box.value);
    if (/^#[0-9A-F]{6}$/.test(next)) swatch.value = next.toLowerCase();
    change(next);
  });
  return el("div", { class: "color-control" }, swatch, box);
}
