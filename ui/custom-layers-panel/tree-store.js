// The rows the panel holds, as the core sent them, and the flat list of rows
// to draw: a row's children follow it while it is open, and a "Show more"
// row follows a page that is not the whole list. An edit the panel asked
// for shows at once, over the row as sent, until the core's next word on
// that row. No DOM here.

export function createTreeStore() {
  const nodes = new Map(); // id -> row
  const lists = new Map(); // parent id (0 for the top level) -> { ids, total }
  const open = new Set();
  const expected = new Map(); // id -> fields an edit on its way will set

  // A row as drawn: as sent, with what is expected over it.
  function view(id) {
    const node = nodes.get(id);
    const over = expected.get(id);
    return node && over ? { ...node, ...over } : node;
  }

  function forget(id) {
    nodes.delete(id);
    open.delete(id);
    const list = lists.get(id);
    lists.delete(id);
    if (list) for (const child of list.ids) if (nodes.get(child)?.parent === id) forget(child);
  }

  // A page of a parent's children: { parent, offset, total, nodes }.
  function applyPage(page) {
    for (const n of page.nodes) nodes.set(n.id, n);
    const ids = page.nodes.map((n) => n.id);
    const before = lists.get(page.parent);
    const kept = page.offset > 0 && before ? before.ids.slice(0, page.offset) : [];
    lists.set(page.parent, { ids: kept.concat(ids), total: page.total });
  }

  return {
    reset(page) {
      nodes.clear();
      lists.clear();
      open.clear();
      expected.clear();
      applyPage(page);
    },
    applyPage,
    // { upsert, remove, lists: [{ parent, ids, total }] }
    applyDelta(delta) {
      for (const n of delta.upsert || []) {
        nodes.set(n.id, n);
        // Settled once the row says what the edit set.
        const over = expected.get(n.id);
        if (over && Object.keys(over).every((key) => n[key] === over[key])) expected.delete(n.id);
      }
      for (const id of delta.remove || []) forget(id);
      for (const l of delta.lists || []) {
        if (l.parent !== 0 && !nodes.has(l.parent)) continue;
        lists.set(l.parent, { ids: l.ids, total: l.total });
      }
    },
    open(id) {
      open.add(id);
    },
    close(id) {
      open.delete(id);
      lists.delete(id); // asked for again when it opens
    },
    // { visible }, { locked } or { name }: shown until settle(id) or a delta
    // that agrees.
    expect(id, fields) {
      if (nodes.has(id)) expected.set(id, { ...expected.get(id), ...fields });
    },
    settle(id) {
      return expected.delete(id);
    },
    isExpected: (id) => expected.has(id),
    isOpen: (id) => open.has(id),
    hasChildren: (id) => lists.has(id),
    node: view,
    get size() {
      return nodes.size;
    },
    // [{ node, depth, hiddenBy, lockedBy, color }] and [{ more: { parent,
    // shown, total }, depth }], top to bottom. hiddenBy and lockedBy: a row
    // above it is hidden or locked, so it is too, whatever its own state.
    // color: its layer's, or its own for a layer.
    rows() {
      const out = [];
      const walk = (parent, depth, hiddenBy, lockedBy, color) => {
        const list = lists.get(parent);
        if (!list) return;
        for (const id of list.ids) {
          const node = view(id);
          if (!node) continue;
          const own = node.layerColor || color;
          out.push({ node, depth, hiddenBy, lockedBy, color: own });
          if (open.has(id)) walk(id, depth + 1, hiddenBy || !node.visible, lockedBy || node.locked, own);
        }
        if (list.total > list.ids.length) {
          out.push({ more: { parent, shown: list.ids.length, total: list.total }, depth });
        }
      };
      walk(0, 0, false, false, null);
      return out;
    },
  };
}
