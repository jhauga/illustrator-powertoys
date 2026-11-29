// Small DOM helpers shared by every window: element building, the on/off
// switch, and status labels. No framework, no build step.

// el("button", { class: "button", onclick: fn, "aria-label": "Retry" }, "Retry")
export function el(tag, attributes = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(attributes)) {
    if (value === undefined || value === null || value === false) continue;
    if (key.startsWith("on") && typeof value === "function") node.addEventListener(key.slice(2), value);
    else if (key === "class") node.className = value;
    else if (key === "dataset") Object.assign(node.dataset, value);
    else node.setAttribute(key, value === true ? "" : String(value));
  }
  for (const child of children.flat()) {
    if (child === null || child === undefined || child === false) continue;
    node.append(child instanceof Node ? child : document.createTextNode(String(child)));
  }
  return node;
}

export function clear(node) {
  while (node.firstChild) node.removeChild(node.firstChild);
  return node;
}

// An accessible on/off switch: a button with role="switch".
export function toggle({ checked, label, disabled = false, onchange }) {
  const button = el("button", {
    type: "button",
    class: "switch",
    role: "switch",
    "aria-checked": checked ? "true" : "false",
    "aria-label": label,
    disabled,
  }, el("span", { class: "switch-thumb", "aria-hidden": "true" }));
  button.addEventListener("click", (event) => {
    event.stopPropagation();
    const next = button.getAttribute("aria-checked") !== "true";
    button.setAttribute("aria-checked", next ? "true" : "false");
    if (onchange) onchange(next, button);
  });
  return button;
}

// A module's state as words and a dot. Color is never the only signal.
const STATES = {
  on: { label: "On", tone: "ok" },
  off: { label: "Off", tone: "off" },
  suspended: { label: "Stopped after errors", tone: "error" },
  safeMode: { label: "Off in safe mode", tone: "warning" },
  gated: { label: "Waiting for your OK", tone: "warning" },
  failed: { label: "Could not start", tone: "error" },
};

export function stateInfo(state) {
  return STATES[state] || { label: state, tone: "off" };
}

export function statusDot(state) {
  const info = stateInfo(state);
  return el("span", { class: `dot dot-${info.tone}`, title: info.label, "aria-hidden": "true" });
}
