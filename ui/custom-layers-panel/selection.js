// What a click on a row asks the core to select, what the panel shows until
// the core answers, and where to scroll when the selection changes on the
// canvas. No DOM here.

import { scrollToShow } from "./virtual-list.js";

// The rows from one to another, both included, in the panel's order but
// with the clicked one last (its layer becomes the current one). Show more
// rows are passed by.
export function rangeIds(rows, fromId, toId) {
  let from = -1;
  let to = -1;
  for (let i = 0; i < rows.length; i++) {
    const node = rows[i].node;
    if (!node) continue;
    if (node.id === fromId) from = i;
    if (node.id === toId) to = i;
  }
  if (to < 0) return [];
  if (from < 0) return [toId];
  const ids = [];
  const step = from <= to ? 1 : -1;
  for (let i = from; i !== to + step; i += step) if (rows[i].node) ids.push(rows[i].node.id);
  return ids;
}

// A click: alone, it selects the row; with Ctrl (Cmd on macOS), it adds or
// takes the row away; with Shift, the rows from the last one clicked; with
// both, those rows as well. { mode, ids, anchor }.
export function clickSelection({ rows, clickedId, anchorId, shift = false, toggle = false }) {
  if (shift && anchorId != null) {
    return { mode: toggle ? "add" : "replace", ids: rangeIds(rows, anchorId, clickedId), anchor: anchorId };
  }
  return { mode: toggle ? "toggle" : "replace", ids: [clickedId], anchor: clickedId };
}

// The selected rows to show at once, before the core's word.
export function expectedSelection(selected, { mode, ids }) {
  const next = mode === "replace" ? new Set() : new Set(selected);
  for (const id of ids) {
    if (mode === "toggle" && selected.has(id)) next.delete(id);
    else next.add(id);
  }
  return next;
}

// After a change on the canvas: the scroll position that shows the first
// row marked, or null when one is in view already or none is marked.
export function scrollForMarked(rows, isMarked, { scrollTop, viewport, rowHeight }) {
  if (rowHeight <= 0) return null;
  const first = Math.max(0, Math.floor(scrollTop / rowHeight));
  const last = Math.min(rows.length, Math.ceil((scrollTop + viewport) / rowHeight));
  for (let i = first; i < last; i++) if (rows[i].node && isMarked(rows[i].node.id)) return null;
  const index = rows.findIndex((r) => r.node && isMarked(r.node.id));
  if (index < 0) return null;
  return scrollToShow(index, { scrollTop, viewport, rowHeight });
}
