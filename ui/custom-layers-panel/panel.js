// The Custom Layers Panel: the document's layers and objects. The core walks
// the document and sends rows; this draws the ones in view, opens and closes
// rows, asks for the next page with Show more, and applies the core's deltas
// as the document changes. The eye and lock columns and a double-click on a
// name ask the core for an edit, shown at once and settled by its answer. A
// click on a row selects its objects, and the canvas's selection marks the
// rows: the core sends it apart from them. Dragging rows moves them, the
// selected ones together. Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A run
// Illustrator's commands through the core (edit-keys.js says why). The
// panel's own menu has Power Rename (rename-sheet.js), three switches that
// are module settings, and the way to the rest of them.

import { createClient } from "../shared/bridge/client.js";
import { createCsxsTransport } from "../shared/bridge/transport-csxs.js";
import { createScriptTransport } from "../shared/bridge/transport-script.js";
import { PANEL_MENU_CLICKED, addEventListener, keepKeys, nativeCep, setPanelMenu, tabKeys } from "../shared/cep.js";
import { clear, el } from "../shared/kit/components.js";
import { followHostTheme } from "../shared/kit/theme.js";
import { draggedIds, dropAt, dropProblem, edgeSpeed } from "./drag.js";
import { keptCommand, keptKeys } from "./edit-keys.js";
import { KIND_LABELS, iconNode } from "./icons.js";
import { POWER_RENAME, SETTINGS, clickedId, menuXml, switchPatch } from "./panel-menu.js";
import { createRenameSheet } from "./rename-sheet.js";
import { clickSelection, expectedSelection, scrollForMarked } from "./selection.js";
import { createTreeStore } from "./tree-store.js";
import { contentHeight, wheelPixels, windowFor } from "./virtual-list.js";

const MODULE = "custom-layers-panel";
const native = nativeCep();
const message = document.getElementById("message");
const scroller = document.getElementById("scroller");
const spacer = document.getElementById("spacer");
const rowsBox = document.getElementById("rows");
const endRule = document.getElementById("end");
const noteBox = document.getElementById("note");
const dropMark = document.getElementById("drop");
const sheetBox = document.getElementById("sheet");
const MAC = /Mac/.test(navigator.platform);
const ALT = MAC ? "Option" : "Alt";
const FIXED = "A PowerToys module keeps this layer as it is.";

const store = createTreeStore();
const state = {
  client: null,
  theme: "followIllustrator",
  settings: {
    rowHeight: 24, bottomPadding: 120, showEndRule: true, indentWidth: 16, wheelMultiplier: 1, syncSelection: true,
    dragCopyMovesDown: false, pathfinderKeepsTopName: false, groupKeepsTopName: false,
  },
  rows: [],
  drawn: { first: -1, last: -1 },
  document: null,
  loading: null,
  renaming: null, // { id, kind, original, input, row }
  // As the core last said, or as a click expects until it answers.
  selection: { selected: new Set(), partial: new Set(), current: 0, version: 0 },
  anchor: null, // the row a Shift-click counts from
  dragged: null, // ids being dragged, drawn faint
};
// For tests and troubleshooting: how long loads and opens took, the edits
// asked for, and the selection's times.
const stats = (window.__iptLayers = {
  loadMs: null, expandMs: null, loads: 0, deltas: 0, lastDeltaAt: 0, resets: 0, edits: 0, lastEdited: null,
  selections: 0, lastSelection: null, selectAskedAt: 0, moves: 0, lastDrop: null, loadRetries: 0,
  commands: 0, lastCommand: null, renames: 0, lastRename: null, menu: null, menuClicks: 0, keyboard: null,
});

const theme = followHostTheme(native, document, () => state.theme);
// Power Rename's sheet, over the panel while it is open.
const sheet = createRenameSheet({
  box: sheetBox,
  rows: () => state.rows,
  selected: () => state.selection.selected,
  submit: powerRename,
  closed: () => scroller.focus({ preventScroll: true }),
});

function request(method, params = {}) {
  return state.client.request(method, params);
}

// --- States ------------------------------------------------------------------

function show(text, button) {
  scroller.hidden = true;
  message.hidden = false;
  clear(message).append(el("p", { class: "muted" }, text), button || null);
}

function showTree() {
  message.hidden = true;
  scroller.hidden = false;
}

// A short word at the panel's foot, such as why an edit was refused.
let noteTimer = 0;
function note(text) {
  clearTimeout(noteTimer);
  noteBox.textContent = text;
  noteBox.hidden = false;
  noteTimer = setTimeout(() => {
    noteBox.hidden = true;
  }, 4000);
}

// --- Drawing -------------------------------------------------------------------

function icon(name, label) {
  const span = el("span", { class: `icon icon-${name}`, title: label || null });
  span.append(iconNode(name));
  return span;
}

function rowElement(row, index) {
  const s = state.settings;
  const top = index * s.rowHeight;
  if (row.more) {
    return el("div", {
      class: "row more",
      role: "treeitem",
      style: `top:${top}px;height:${s.rowHeight}px;padding-left:${56 + row.depth * s.indentWidth}px`,
      onclick: () => more(row.more.parent, row.more.shown),
    }, `Show more (${row.more.shown} of ${row.more.total})`);
  }
  const n = row.node;
  const opens = n.childCount > 0;
  const isOpen = store.isOpen(n.id);
  const isLayer = n.kind === "layer" || n.kind === "sublayer";
  const fixed = Boolean(n.decorative);
  const sel = state.selection;
  const selected = sel.selected.has(n.id);
  const classes = ["row", n.kind];
  if (!n.visible || row.hiddenBy) classes.push("is-hidden");
  if (selected) classes.push("is-selected");
  else if (sel.partial.has(n.id)) classes.push("is-partial");
  if (sel.current === n.id) classes.push("is-current");
  if (state.dragged && state.dragged.has(n.id)) classes.push("is-dragged");
  if (n.template) classes.push("is-template");
  if (n.printable === false) classes.push("is-noprint");
  if (n.clip) classes.push("is-clip");
  return el("div", {
    class: classes.join(" "),
    role: "treeitem",
    "aria-level": String(row.depth + 1),
    "aria-expanded": opens ? String(isOpen) : false,
    "aria-selected": String(selected),
    dataset: { id: String(n.id) },
    style: `top:${top}px;height:${s.rowHeight}px${row.color ? `;--row-color:${row.color}` : ""}`,
  },
  // Handled on the list (see below), so a redraw cannot drop a click.
  el("button", {
    type: "button",
    class: `col toggle eye${row.hiddenBy ? " inherited" : ""}`,
    dataset: { col: "visible" },
    "aria-label": `${n.visible ? "Hide" : "Show"} ${n.name}`,
    "aria-pressed": String(n.visible),
    title: fixed ? FIXED : `${n.visible ? "Hide" : "Show"} (${ALT}-click: all the others)`,
    disabled: fixed,
  }, icon(n.visible ? "eye" : "eyeOff")),
  el("button", {
    type: "button",
    class: `col toggle lock${n.locked ? " is-on" : ""}${row.lockedBy ? " inherited" : ""}`,
    dataset: { col: "locked" },
    "aria-label": `${n.locked ? "Unlock" : "Lock"} ${n.name}`,
    "aria-pressed": String(n.locked),
    title: fixed ? FIXED : `${n.locked ? "Unlock" : "Lock"} (${ALT}-click: all the others)`,
    disabled: fixed,
  }, icon("lock")),
  el("span", { class: "tree", style: `padding-left:${row.depth * s.indentWidth}px` },
    opens
      ? el("button", {
        type: "button",
        class: "caret",
        "aria-label": isOpen ? `Close ${n.name}` : `Open ${n.name}`,
        onclick: (event) => {
          event.stopPropagation();
          toggle(n.id);
        },
      }, icon(isOpen ? "caretDown" : "caretRight"))
      : el("span", { class: "caret-space" }),
    isLayer && n.layerColor ? el("span", { class: "swatch", style: `background:${n.layerColor}` }) : null,
    icon(n.kind, KIND_LABELS[n.kind]),
    el("span", { class: "name", title: fixed ? null : "Double-click to rename" }, n.name)),
  el("span", { class: "sel", "aria-hidden": "true" }));
}

function layout() {
  const s = state.settings;
  spacer.style.height = `${contentHeight(state.rows.length, s.rowHeight, s.bottomPadding)}px`;
  endRule.hidden = !s.showEndRule;
  endRule.style.top = `${state.rows.length * s.rowHeight}px`;
  draw(true);
}

// Rows drawn, by index. Each sits at its index's place, so scrolling keeps
// the ones still in view and makes only those coming into it; full draws
// (new rows, new settings) make them all again.
let drawnRows = new Map();
function draw(full = false) {
  const w = windowFor({
    scrollTop: scroller.scrollTop,
    viewport: scroller.clientHeight || 600,
    rowHeight: state.settings.rowHeight,
    count: state.rows.length,
  });
  if (!full && w.first === state.drawn.first && w.last === state.drawn.last) return;
  state.drawn = { first: w.first, last: w.last };
  if (full) {
    // A row being renamed is kept, input and all, at its new place.
    const keep = state.renaming ? state.renaming.row : null;
    for (const child of [...rowsBox.children]) if (child !== keep) child.remove();
    drawnRows = new Map();
    if (keep) {
      const i = state.rows.findIndex((r) => r.node && r.node.id === state.renaming.id);
      if (i >= w.first && i < w.last) {
        keep.style.top = `${i * state.settings.rowHeight}px`;
        keep.style.height = `${state.settings.rowHeight}px`;
        drawnRows.set(i, keep);
      } else {
        dropRename(i >= 0); // gone, or out of view: saved if still there
        keep.remove();
      }
    }
  }
  for (const [i, row] of drawnRows) {
    if (i < w.first || i >= w.last) {
      if (state.renaming && row === state.renaming.row) dropRename(true);
      row.remove();
      drawnRows.delete(i);
    }
  }
  const frag = document.createDocumentFragment();
  for (let i = w.first; i < w.last; i++) {
    if (drawnRows.has(i)) continue;
    const row = rowElement(state.rows[i], i);
    drawnRows.set(i, row);
    frag.append(row);
  }
  rowsBox.append(frag);
}

function refresh() {
  state.rows = store.rows();
  layout();
  if (sheet.isOpen()) sheet.update();
}

stats.reload = () => load();

// The rows' words, and what one draw costs while scrolling through them
// (a draw per scroll step, as the scroll handler does), for scenarios.
stats.rowNames = () => state.rows.map((r) => (r.more ? `Show more ${r.more.shown}/${r.more.total}` : r.node.name));
stats.measureDraw = (steps = 100, rowsPerStep = 7) => {
  const times = [];
  const room = Math.max(1, scroller.scrollHeight - scroller.clientHeight);
  for (let i = 0; i < steps; i++) {
    scroller.scrollTop = (i * rowsPerStep * state.settings.rowHeight) % room;
    const start = performance.now();
    draw();
    times.push(performance.now() - start);
  }
  scroller.scrollTop = 0;
  draw();
  times.sort((a, b) => a - b);
  return { median: times[Math.floor(times.length / 2)], max: times[times.length - 1], rows: state.rows.length };
};

let frame = 0;
scroller.addEventListener("scroll", () => {
  if (!frame) frame = requestAnimationFrame(() => {
    frame = 0;
    draw();
  });
});
// The panel's own scroll speed: Scroll Boost does not reach HTML panels (S1).
scroller.addEventListener("wheel", (event) => {
  if (event.ctrlKey) return;
  event.preventDefault();
  scroller.scrollTop += wheelPixels(event, {
    multiplier: state.settings.wheelMultiplier,
    rowHeight: state.settings.rowHeight,
    viewport: scroller.clientHeight,
  });
}, { passive: false });
new ResizeObserver(() => {
  state.drawn = { first: -1, last: -1 };
  draw();
}).observe(scroller);

// The eye and lock columns, a click anywhere else on a row, and a
// double-click on a name.
rowsBox.addEventListener("click", (event) => {
  if (skipClick) {
    skipClick = false; // the end of a drag, not a click
    return;
  }
  const button = event.target.closest(".toggle");
  if (button) {
    // A pointer acted as it went down (below); this is the keyboard's.
    if (event.detail === 0) pressColumn(button, event.altKey);
    return;
  }
  if (event.target.closest(".caret, input")) return;
  // The first click of a double-click selects the row, and the redraw that
  // follows replaces it, so the browser sends no dblclick: the second click
  // starts the rename.
  if (event.detail === 2 && event.target.closest(".name")) {
    renameAt(event.target.closest(".name"));
    return;
  }
  const row = event.target.closest(".row");
  if (row && row.dataset.id) selectRow(Number(row.dataset.id), event);
});
rowsBox.addEventListener("dblclick", (event) => {
  const name = event.target.closest(".name");
  if (name) renameAt(name);
});

// The eye and lock act as the pointer goes down, as in the native panel:
// a click is lost when a redraw replaces the button under the pointer, as
// the one ending a rename does.
rowsBox.addEventListener("pointerdown", (event) => {
  const button = event.button === 0 ? event.target.closest(".toggle") : null;
  if (button) pressColumn(button, event.altKey);
});

function pressColumn(button, others) {
  const row = button.closest(".row");
  const n = row && row.dataset.id ? store.node(Number(row.dataset.id)) : null;
  if (n && !button.disabled) setColumn(n, button.dataset.col, others);
}

function renameAt(name) {
  const row = name.closest(".row");
  const n = row && row.dataset.id ? store.node(Number(row.dataset.id)) : null;
  if (n && !(state.renaming && state.renaming.id === n.id)) startRename(n, name);
}

// Copy, Cut, Paste and Select All, which would never reach Illustrator
// from here: the core runs them, after any selection asked for before.
document.addEventListener("keydown", (event) => {
  const command = state.client && state.document && !drag && !sheet.isOpen() ? keptCommand(event, MAC) : null;
  if (!command) return;
  event.preventDefault();
  stats.commands++;
  stats.lastCommand = command;
  request(`${MODULE}.command`, { command }).catch((error) => note((error && error.message) || String(error)));
});

// Swatch Guard counts a click in an HTML panel as the Libraries panel's,
// unless the panel says it was its own.
document.addEventListener("pointerdown", () => {
  if (state.client) request("core.panelPointer").catch(() => {});
}, true);

// Closing: the core stops following the document for a panel that is gone.
window.addEventListener("pagehide", () => {
  if (state.client) request(`${MODULE}.closed`).catch(() => {});
});

// --- The tree -------------------------------------------------------------------

// A load asked for while one is on its way runs again after it, since the
// answer on its way may be of the document before. While Illustrator is
// busy (a long script, or a dialog), the tree waits its turn: the panel
// tries again until it comes.
let loadAgain = false;
let loadRetry = 0;
async function load() {
  if (state.loading) {
    loadAgain = true;
    return state.loading;
  }
  clearTimeout(loadRetry);
  state.loading = (async () => {
    const start = performance.now();
    try {
      const page = await state.client.request(`${MODULE}.tree`, {}, { timeoutMs: 30000 });
      state.document = page.document;
      stats.loads++;
      updateMenu();
      if (!page.document) {
        sheet.close();
        show("No document is open.");
        return;
      }
      store.reset(page);
      state.selection = { ...state.selection, version: 0 };
      state.anchor = null;
      showTree();
      refresh();
      applySelection(page.selection);
      await new Promise((resolve) => requestAnimationFrame(resolve));
      stats.loadMs = performance.now() - start;
    } catch (error) {
      if (error.code === "moduleOff") {
        await checkModule();
      } else if (error.code === "timeout") {
        stats.loadRetries++;
        if (!state.document) show("Illustrator is busy; the layers load when it is done.");
        loadRetry = setTimeout(load, 2000);
      } else {
        show(`The layers did not load: ${error.message || error}`);
      }
    } finally {
      state.loading = null;
      if (loadAgain) {
        loadAgain = false;
        load();
      }
    }
  })();
  return state.loading;
}

async function toggle(id) {
  if (store.isOpen(id)) {
    store.close(id);
    refresh();
    request(`${MODULE}.collapse`, { id }).catch(() => {});
    return;
  }
  store.open(id);
  const start = performance.now();
  try {
    const page = await request(`${MODULE}.children`, { id, offset: 0 });
    store.applyPage(page);
    refresh();
    applySelection(page.selection);
    await new Promise((resolve) => requestAnimationFrame(resolve));
    stats.expandMs = performance.now() - start;
  } catch (error) {
    store.close(id);
    if (error.code === "stale") load();
    else refresh();
  }
}

async function more(parent, shown) {
  try {
    const page = await request(`${MODULE}.children`, { id: parent, offset: shown });
    store.applyPage(page);
    refresh();
    applySelection(page.selection);
  } catch (error) {
    if (error.code === "stale") load();
  }
}

// --- Edits ---------------------------------------------------------------------------

// What an edit set shows until the core's answer, or for three seconds.
const expiries = new Map();
function expire(id) {
  clearTimeout(expiries.get(id));
  expiries.set(id, setTimeout(() => {
    expiries.delete(id);
    if (store.settle(id)) refresh();
  }, 3000));
}

function failed(id, error) {
  if (store.settle(id)) refresh();
  if (error && error.code === "stale") load();
  else note((error && error.message) || String(error));
}

// A click in the eye or lock column; with Alt (Option), all the others
// under the same parent, as the core decides from the document.
function setColumn(n, what, others) {
  if (!state.client) return;
  const params = { id: n.id, what };
  if (others) {
    params.others = true;
  } else {
    params.value = what === "visible" ? !n.visible : !n.locked;
    store.expect(n.id, { [what]: params.value });
    expire(n.id);
    refresh();
  }
  stats.edits++;
  request(`${MODULE}.set`, params).catch((error) => failed(n.id, error));
}

function startRename(n, nameNode) {
  if (n.decorative) {
    note(FIXED);
    return;
  }
  if (state.renaming) endRename(true, false);
  const input = el("input", {
    type: "text",
    class: "rename",
    value: n.name,
    spellcheck: "false",
    "aria-label": `Rename ${n.name}`,
  });
  state.renaming = { id: n.id, kind: n.kind, original: n.name, input, row: nameNode.closest(".row") };
  nameNode.replaceWith(input);
  input.addEventListener("keydown", (event) => {
    event.stopPropagation();
    if (event.key === "Enter") {
      event.preventDefault();
      endRename(true, true);
    } else if (event.key === "Escape") {
      event.preventDefault();
      endRename(false, true);
    }
  });
  // Clicking elsewhere saves, as in the native panel.
  input.addEventListener("blur", () => {
    if (state.renaming && state.renaming.input === input) endRename(true, false);
  });
  input.addEventListener("dblclick", (event) => event.stopPropagation());
  input.focus();
  input.select();
}

// Ends a rename without touching the page: the next draw shows the name.
// A layer's empty name is no name, so it is left as it was; an object's
// goes back to its default.
function dropRename(save) {
  const r = state.renaming;
  if (!r) return null;
  state.renaming = null; // first, so a blur on the way does nothing
  const name = r.input.value;
  const isLayer = r.kind === "layer" || r.kind === "sublayer";
  if (save && name !== r.original && !(isLayer && name === "")) {
    if (name !== "") store.expect(r.id, { name });
    expire(r.id);
    stats.edits++;
    request(`${MODULE}.rename`, { id: r.id, name }).catch((error) => failed(r.id, error));
  }
  return r;
}

// Puts the name back in place of the input, rather than drawing every row
// again, so a click that ended the rename still lands where it was aimed.
function endRename(save, refocus) {
  const r = dropRename(save);
  if (!r) return;
  const n = store.node(r.id);
  r.input.replaceWith(el("span", { class: "name", title: "Double-click to rename" }, n ? n.name : r.original));
  if (refocus) scroller.focus({ preventScroll: true });
}

// --- Selection -------------------------------------------------------------------------

function selectRow(id, event) {
  if (!state.client || !state.settings.syncSelection) return;
  const ask = clickSelection({
    rows: state.rows,
    clickedId: id,
    anchorId: state.anchor,
    shift: event.shiftKey,
    toggle: MAC ? event.metaKey : event.ctrlKey,
  });
  if (!ask.ids.length) return;
  state.anchor = ask.anchor;
  state.selection = { ...state.selection, selected: expectedSelection(state.selection.selected, ask) };
  stats.selectAskedAt = performance.now();
  draw(true);
  request(`${MODULE}.select`, { ids: ask.ids, mode: ask.mode }).catch((error) => {
    if (error && error.code === "stale") load();
    else note((error && error.message) || String(error));
  });
}

// From the core: the rows it holds that are selected or hold something
// selected. An older one than the panel has is passed by.
function applySelection(sel) {
  if (!sel || sel.version < state.selection.version) return;
  state.selection = {
    selected: new Set(sel.selected || []),
    partial: new Set(sel.partial || []),
    current: sel.current || 0,
    version: sel.version,
  };
  stats.selections++;
  stats.lastSelection = {
    cause: sel.cause, count: state.selection.selected.size, partial: state.selection.partial.size,
    refused: sel.refused || 0, at: performance.now(),
  };
  if (sel.cause === "document") {
    const marked = (id) => state.selection.selected.has(id) || state.selection.partial.has(id);
    const top = scrollForMarked(state.rows, marked, {
      scrollTop: scroller.scrollTop,
      viewport: scroller.clientHeight,
      rowHeight: state.settings.rowHeight,
    });
    if (top !== null) scroller.scrollTop = top;
  } else if (sel.refused) {
    note(sel.refused === 1 ? "A hidden or locked row cannot be selected."
      : `${sel.refused} rows are hidden or locked, so they were not selected.`);
  }
  draw(true);
}

// --- Dragging --------------------------------------------------------------------------

// A press on a row becomes a drag once the pointer has moved a few pixels;
// before that it is a click. Esc puts everything back.
let press = null;
let drag = null; // { ids, drop, problem, pointerY, frame }
let skipClick = false;
const parentOf = (id) => (store.node(id) || {}).parent || 0;

rowsBox.addEventListener("pointerdown", (event) => {
  skipClick = false;
  if (event.button !== 0 || state.renaming || event.target.closest(".toggle, .caret, input")) return;
  const row = event.target.closest(".row");
  if (!row || !row.dataset.id) return;
  press = { id: Number(row.dataset.id), x: event.clientX, y: event.clientY, pointerId: event.pointerId };
});
window.addEventListener("pointermove", (event) => {
  if (!press) return;
  if (!drag) {
    if (Math.abs(event.clientX - press.x) < 5 && Math.abs(event.clientY - press.y) < 5) return;
    startDrag();
  }
  drag.pointerY = event.clientY;
  updateDrop();
});
window.addEventListener("pointerup", () => {
  press = null;
  if (drag) {
    skipClick = true;
    endDrag(true);
  }
});
window.addEventListener("pointercancel", () => {
  press = null;
  if (drag) endDrag(false);
});
window.addEventListener("keydown", (event) => {
  if (drag && event.key === "Escape") {
    event.preventDefault();
    press = null;
    endDrag(false);
  }
});

function startDrag() {
  const ids = draggedIds({ rows: state.rows, grabbed: press.id, selected: state.selection.selected, parentOf });
  drag = { ids, drop: null, problem: null, pointerY: press.y, frame: 0 };
  try {
    scroller.setPointerCapture(press.pointerId);
  } catch {
    // a pointer the page did not see go down
  }
  document.body.classList.add("is-dragging");
  state.dragged = new Set(ids);
  draw(true);
  drag.frame = requestAnimationFrame(edgeScroll);
}

function updateDrop() {
  const rect = scroller.getBoundingClientRect();
  const s = state.settings;
  drag.drop = dropAt({
    rows: state.rows,
    y: drag.pointerY - rect.top + scroller.scrollTop,
    rowHeight: s.rowHeight,
    dragged: drag.ids,
    parentOf,
    isOpen: store.isOpen,
  });
  drag.problem = drag.drop ? dropProblem({ drop: drag.drop, dragged: drag.ids, nodeOf: store.node }) : null;
  const d = drag.drop;
  if (!d) {
    dropMark.hidden = true;
    return;
  }
  dropMark.hidden = false;
  dropMark.className = `drop ${d.place === "into" ? "into" : "line"}${drag.problem ? " is-refused" : ""}`;
  dropMark.title = drag.problem || "";
  if (d.place === "into") {
    dropMark.style.top = `${d.index * s.rowHeight}px`;
    dropMark.style.height = `${s.rowHeight}px`;
    dropMark.style.left = "0px";
  } else {
    dropMark.style.top = `${(d.place === "above" ? d.index : d.index + 1) * s.rowHeight - 1}px`;
    dropMark.style.height = "";
    dropMark.style.left = `${44 + 16 + d.depth * s.indentWidth}px`;
  }
}

// Held near the top or bottom edge, the list scrolls, and the drop follows.
function edgeScroll() {
  if (!drag) return;
  const rect = scroller.getBoundingClientRect();
  const speed = edgeSpeed(drag.pointerY - rect.top, rect.height);
  if (speed) {
    scroller.scrollTop += speed;
    updateDrop();
  }
  drag.frame = requestAnimationFrame(edgeScroll);
}

function endDrag(commit) {
  const d = drag;
  drag = null;
  cancelAnimationFrame(d.frame);
  dropMark.hidden = true;
  document.body.classList.remove("is-dragging");
  state.dragged = null;
  draw(true);
  stats.lastDrop = d.drop ? { ...d.drop, ids: d.ids, problem: d.problem, commit } : { ids: d.ids, commit };
  if (!commit || !d.drop) return;
  if (d.problem) {
    note(d.problem);
    return;
  }
  stats.moves++;
  request(`${MODULE}.move`, { ids: d.ids, target: d.drop.target, place: d.drop.place }).catch((error) => {
    if (error && error.code === "stale") load();
    else note((error && error.message) || String(error));
  });
}

// --- Power Rename and the panel's menu ---------------------------------------------------

// Each new name shows at once, settled by the core's answer or after three
// seconds, as one edit's is: one undo step.
function powerRename(names) {
  if (!state.client) return;
  for (const { id, name } of names) if (name !== "") store.expect(id, { name });
  setTimeout(() => {
    let settled = false;
    for (const { id } of names) if (store.settle(id)) settled = true;
    if (settled) refresh();
  }, 3000);
  refresh();
  stats.renames++;
  stats.lastRename = { count: names.length, at: performance.now() };
  request(`${MODULE}.renameMany`, { items: names }).catch((error) => {
    for (const { id } of names) if (store.settle(id)) refresh();
    if (error && error.code === "stale") load();
    note((error && error.message) || String(error));
  });
}

function openRename() {
  if (!state.client || !state.document) {
    note("Open a document to rename its layers.");
    return;
  }
  if (state.renaming) endRename(true, false);
  sheet.open();
  takeKeyboard();
}

// A docked panel keeps no keyboard after a choice from its menu, so what
// is typed in the sheet would still reach Illustrator's shortcuts: the
// core clicks the page's top-left corner (the sheet's margin) for it.
function takeKeyboard() {
  if (!state.client || document.hasFocus()) return;
  const ratio = window.devicePixelRatio || 1;
  const px = (n) => Math.round(n * ratio);
  request("core.focusPage", { left: px(window.screenX), top: px(window.screenY), width: px(window.innerWidth), height: px(window.innerHeight) })
    .then((result) => { stats.keyboard = Boolean(result && result.focused); })
    .catch(() => { stats.keyboard = false; });
}

// Set again only when it changes: each switch checked as the settings say.
function updateMenu() {
  const xml = menuXml(state.settings, { canRename: Boolean(state.client && state.document) });
  if (xml === stats.menu) return;
  if (setPanelMenu(native, xml)) stats.menu = xml;
}

function onMenu(event) {
  const id = clickedId(event);
  stats.menuClicks++;
  if (id === POWER_RENAME) {
    openRename();
  } else if (id === SETTINGS) {
    if (state.client) request("core.openWindow", { window: "settings", page: MODULE }).catch(() => {});
  } else {
    const patch = switchPatch(id, state.settings);
    if (!patch || !state.client) return;
    state.settings = { ...state.settings, ...patch };
    updateMenu();
    request("core.setSettings", { module: MODULE, patch }).catch((error) => {
      note((error && error.message) || String(error));
      readSettings();
    });
  }
}
// For scenarios: an item as the menu would choose it.
stats.chooseMenu = (id) => onMenu({ data: { menuId: id } });

// --- The module and its settings -----------------------------------------------------

async function readSettings() {
  try {
    const result = await request("core.getSettings", { module: MODULE });
    state.settings = { ...state.settings, ...result.values };
    layout();
    updateMenu();
  } catch {
    // keeps what it has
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

// On, or the "off" state with a way to its settings.
async function checkModule() {
  try {
    const list = (await request("core.listModules")).modules || [];
    const me = list.find((m) => m.id === MODULE);
    if (me && me.state === "on") return true;
    show("The Custom Layers Panel is off.", el("button", {
      type: "button",
      class: "button",
      onclick: () => request("core.openWindow", { window: "settings", page: MODULE }).catch(() => {}),
    }, "Open its settings"));
  } catch (error) {
    show(`The PowerToys core is not answering (${error.code || "error"}).`);
  }
  return false;
}

async function start() {
  await readSettings();
  if (await checkModule()) await load();
}

// The core may still be starting when the panel loads with the workspace:
// it tries again for ten seconds.
async function connect() {
  if (!native) {
    show("This panel runs inside Illustrator: open it from Window > PowerToys > Layers (PowerToys).");
    return;
  }
  // Tab too, for the Power Rename sheet's fields.
  keepKeys(native, [...keptKeys(MAC), ...tabKeys()]);
  addEventListener(native, PANEL_MENU_CLICKED, onMenu);
  updateMenu();
  state.client = createClient({
    transport: createCsxsTransport(native),
    bulkTransport: createScriptTransport(native),
    client: "layers",
  });
  state.client.on(`${MODULE}.delta`, (delta) => {
    store.applyDelta(delta);
    stats.deltas++;
    stats.lastDeltaAt = performance.now();
    refresh();
  });
  // After each edit the core makes for the panel, its delta first.
  state.client.on(`${MODULE}.edited`, (edited) => {
    if (!edited) return;
    stats.lastEdited = { ...edited, at: performance.now() };
    let settled = false;
    for (const id of Array.isArray(edited.ids) ? edited.ids : [edited.id]) {
      clearTimeout(expiries.get(id));
      expiries.delete(id);
      if (store.settle(id)) settled = true;
    }
    if (settled) refresh();
    if (edited.ok === false) note(edited.message || "That change did not take.");
  });
  state.client.on(`${MODULE}.selection`, applySelection);
  state.client.on(`${MODULE}.reset`, () => {
    stats.resets++;
    load();
  });
  state.client.on("core.moduleStateChanged", (payload) => {
    if (payload && payload.module === MODULE) start();
  });
  state.client.on("core.settingsChanged", (payload) => {
    if (payload && payload.module === MODULE) readSettings();
    if (payload && payload.module === "core") readTheme();
  });
  state.client.on("core.documentChanged", (payload) => {
    // Opened, switched or closed: the core's reset follows when the panel
    // shows a document; with none shown yet, load here.
    if (!state.document && payload && payload.active) load();
  });
  const until = Date.now() + 10000;
  for (;;) {
    try {
      const hello = await state.client.request("core.hello", {}, { timeoutMs: 2000 });
      state.client.setBulk(hello.bulk);
      break;
    } catch (error) {
      if (Date.now() > until) {
        show(`The PowerToys core is not answering (${error.code || "error"}).`);
        return;
      }
      await new Promise((resolve) => setTimeout(resolve, 1000));
    }
  }
  await readTheme();
  await start();
}

connect();
