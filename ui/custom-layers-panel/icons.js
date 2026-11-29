// The panel's small icons: one per kind of row, and the eye and the lock.
// 12 by 12, drawn in the text's color so they follow the theme.

const svg = (body) =>
  `<svg viewBox="0 0 12 12" width="12" height="12" fill="none" stroke="currentColor" stroke-width="1.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${body}</svg>`;

const SHAPES = {
  layer: '<path d="M6 1.5 11 4 6 6.5 1 4Z"/><path d="M1 6.5 6 9 11 6.5"/>',
  sublayer: '<path d="M6 2.5 10.5 4.7 6 6.9 1.5 4.7Z"/><path d="M1.5 7.2 6 9.4 10.5 7.2"/>',
  group: '<rect x="1.5" y="2.5" width="9" height="7" rx="1"/><path d="M1.5 4.5h9"/>',
  clipGroup: '<rect x="1.5" y="1.5" width="9" height="9" rx="1" stroke-dasharray="2 1.2"/><circle cx="6" cy="6" r="2.2"/>',
  compound: '<circle cx="4.5" cy="6" r="3"/><circle cx="7.5" cy="6" r="3"/>',
  path: '<path d="M1.5 9.5C3 2 9 10 10.5 2.5"/><circle cx="1.5" cy="9.5" r=".8"/><circle cx="10.5" cy="2.5" r=".8"/>',
  text: '<path d="M2.5 2.5h7M6 2.5v7.5M4.5 10h3"/>',
  placed: '<path d="M5 7 7 5"/><path d="M4.2 5.2 3 6.4a1.9 1.9 0 0 0 2.6 2.6l1.2-1.2"/><path d="M7.8 6.8 9 5.6A1.9 1.9 0 0 0 6.4 3L5.2 4.2"/>',
  raster: '<rect x="1.5" y="2" width="9" height="8" rx="1"/><path d="m2 9 3-3.2 2.2 2.1 1.3-1.2L10 8.5"/><circle cx="8" cy="4.3" r=".8"/>',
  symbol: '<path d="M6 1.5 10.5 6 6 10.5 1.5 6Z"/>',
  mesh: '<rect x="1.5" y="1.5" width="9" height="9" rx="1"/><path d="M6 1.5v9M1.5 6h9"/>',
  plugin: '<rect x="2" y="2" width="8" height="8" rx="2"/><path d="M5 6h2M6 5v2"/>',
  other: '<circle cx="6" cy="6" r="2"/>',
  eye: '<path d="M1 6s1.8-3.5 5-3.5S11 6 11 6 9.2 9.5 6 9.5 1 6 1 6Z"/><circle cx="6" cy="6" r="1.5"/>',
  eyeOff: '<path d="M1 6s1.8-3.5 5-3.5S11 6 11 6 9.2 9.5 6 9.5 1 6 1 6Z" opacity=".35"/><path d="M2 10 10 2"/>',
  lock: '<rect x="2.5" y="5.5" width="7" height="5" rx="1"/><path d="M4 5.5V4a2 2 0 0 1 4 0v1.5"/>',
  caretRight: '<path d="M4.5 3 7.5 6 4.5 9"/>',
  caretDown: '<path d="M3 4.5 6 7.5 9 4.5"/>',
};

export function iconMarkup(name) {
  return svg(SHAPES[name] || SHAPES.other);
}

// An icon as a node, parsed once per name and cloned after that: a draw
// makes dozens of them.
const parsed = new Map();
export function iconNode(name, doc = globalThis.document) {
  let template = parsed.get(name);
  if (!template) {
    const holder = doc.createElement("span");
    holder.innerHTML = iconMarkup(name);
    template = holder.firstChild;
    parsed.set(name, template);
  }
  return template.cloneNode(true);
}

export const KIND_LABELS = {
  layer: "Layer",
  sublayer: "Sublayer",
  group: "Group",
  clipGroup: "Clipping group",
  compound: "Compound path",
  path: "Path",
  text: "Text",
  placed: "Linked file",
  raster: "Image",
  symbol: "Symbol",
  mesh: "Mesh",
  plugin: "Plug-in object",
  other: "Object",
};
