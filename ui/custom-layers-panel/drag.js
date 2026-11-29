// Dragging rows: which rows a drag moves, where the pointer would drop them,
// what the panel can tell at once is refused, and how fast the list scrolls
// at its edges. The core decides the rest. No DOM here.

const OPENS = new Set(["layer", "sublayer", "group", "clipGroup"]);
const isLayer = (kind) => kind === "layer" || kind === "sublayer";

// The row and every row above it.
function chain(id, parentOf) {
  const out = [];
  const seen = new Set();
  while (id && !seen.has(id)) {
    seen.add(id);
    out.push(id);
    id = parentOf(id);
  }
  return out;
}

// The rows a drag moves, top first as shown: the selected ones when the
// grabbed row is one of them, the grabbed one alone else; none inside
// another of them, which moves with it.
export function draggedIds({ rows, grabbed, selected, parentOf }) {
  const pick = selected && selected.has(grabbed) ? selected : new Set([grabbed]);
  const shown = rows.filter((r) => r.node && pick.has(r.node.id)).map((r) => r.node.id);
  const set = new Set(shown);
  return shown.filter((id) => !chain(parentOf(id), parentOf).some((up) => set.has(up)));
}

// Where a drop at y (in the list's own coordinates, scrolled in) would put
// the rows: { target, place: above | below | into, index, depth }, or null
// over a Show more row, a dragged row or anything inside one. The middle
// half of a layer or group is into it; just under an open one, its top
// inside; past the last row, under the last top-level one.
export function dropAt({ rows, y, rowHeight, dragged, parentOf, isOpen }) {
  if (!rows.length || rowHeight <= 0) return null;
  let index = Math.floor(y / rowHeight);
  let place = null;
  if (index < 0) {
    index = 0;
    place = "above";
  } else if (index >= rows.length) {
    index = rows.length - 1;
    while (index >= 0 && (!rows[index].node || rows[index].depth > 0)) index--;
    if (index < 0) return null;
    place = "below";
  }
  const row = rows[index];
  if (!row.node) return null;
  if (!place) {
    const f = y / rowHeight - index;
    const opens = OPENS.has(row.node.kind);
    if (opens) place = f < 0.25 ? "above" : f > 0.75 ? "below" : "into";
    else place = f < 0.5 ? "above" : "below";
    const next = rows[index + 1];
    if (place === "below" && opens && isOpen(row.node.id) && next && next.depth > row.depth) place = "into";
  }
  const moving = new Set(dragged);
  if (chain(row.node.id, parentOf).some((id) => moving.has(id))) return null;
  return { target: row.node.id, place, index, depth: row.depth };
}

// What the panel can say at once of a drop the core would refuse, or null.
export function dropProblem({ drop, dragged, nodeOf }) {
  const target = nodeOf(drop.target);
  if (!target) return null;
  const destId = drop.place === "into" ? target.id : target.parent;
  const dest = destId ? nodeOf(destId) : null;
  const kinds = dragged.map((id) => (nodeOf(id) || {}).kind);
  if (!dest && kinds.some((k) => !isLayer(k))) return "Objects go inside a layer.";
  if (dest && (dest.kind === "group" || dest.kind === "clipGroup") && kinds.some(isLayer)) {
    return "A layer cannot go inside a group.";
  }
  for (let id = destId; id; id = (nodeOf(id) || {}).parent) {
    const n = nodeOf(id);
    if (n && n.locked) return "That layer or group is locked.";
  }
  return null;
}

// Pixels a frame to scroll with the pointer at y in a list height tall:
// up near the top, down near the bottom, faster nearer the edge.
export function edgeSpeed(y, height, { edge = 32, max = 20 } = {}) {
  if (y < edge) return -Math.ceil(max * Math.min(1, (edge - y) / edge));
  if (y > height - edge) return Math.ceil(max * Math.min(1, (y - (height - edge)) / edge));
  return 0;
}
