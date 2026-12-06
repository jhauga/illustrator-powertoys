import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { draggedIds, dropAt, dropProblem, edgeSpeed } from '../../ui/custom-layers-panel/drag.js';
import { keptCommand, keptKeys } from '../../ui/custom-layers-panel/edit-keys.js';
import { clickSelection, expectedSelection, rangeIds, scrollForMarked } from '../../ui/custom-layers-panel/selection.js';
import { createTreeStore } from '../../ui/custom-layers-panel/tree-store.js';
import { contentHeight, scrollToShow, wheelPixels, windowFor } from '../../ui/custom-layers-panel/virtual-list.js';

const layer = (id, name, childCount = 0) => ({ id, parent: 0, kind: 'layer', name, depth: 0, childCount, visible: true, locked: false });
const path = (id, parent, name, depth = 1) => ({ id, parent, kind: 'path', name, depth, childCount: 0, visible: true, locked: false });

function twoLayers() {
  const store = createTreeStore();
  store.reset({ parent: 0, offset: 0, total: 2, nodes: [layer(1, 'Layer 2', 3), layer(2, 'Layer 1')] });
  return store;
}

const names = (rows) => rows.map((r) => (r.more ? `more ${r.more.shown}/${r.more.total}` : r.node.name));

describe('the tree store', () => {
  test('starts with the top-level layers', () => {
    assert.deepEqual(names(twoLayers().rows()), ['Layer 2', 'Layer 1']);
  });
  test('an open row shows its children under it, a page at a time', () => {
    const store = twoLayers();
    store.open(1);
    store.applyPage({ parent: 1, offset: 0, total: 3, nodes: [path(3, 1, 'A'), path(4, 1, 'B')] });
    assert.deepEqual(names(store.rows()), ['Layer 2', 'A', 'B', 'more 2/3', 'Layer 1']);
    const more = store.rows()[3];
    assert.deepEqual([more.more.parent, more.depth], [1, 1]);
    store.applyPage({ parent: 1, offset: 2, total: 3, nodes: [path(5, 1, 'C')] });
    assert.deepEqual(names(store.rows()), ['Layer 2', 'A', 'B', 'C', 'Layer 1']);
  });
  test('a closed row hides its children, and asks again when it opens', () => {
    const store = twoLayers();
    store.open(1);
    store.applyPage({ parent: 1, offset: 0, total: 1, nodes: [path(3, 1, 'A')] });
    store.close(1);
    assert.deepEqual(names(store.rows()), ['Layer 2', 'Layer 1']);
    assert.equal(store.hasChildren(1), false);
  });
  test('a delta renames, adds, reorders and removes', () => {
    const store = twoLayers();
    store.open(1);
    store.applyPage({ parent: 1, offset: 0, total: 2, nodes: [path(3, 1, 'A'), path(4, 1, 'B')] });
    store.applyDelta({
      upsert: [{ ...path(4, 1, 'B renamed') }, layer(6, 'Layer 3')],
      remove: [3],
      lists: [{ parent: 0, ids: [6, 1, 2], total: 3 }, { parent: 1, ids: [4], total: 1 }],
    });
    assert.deepEqual(names(store.rows()), ['Layer 3', 'Layer 2', 'B renamed', 'Layer 1']);
    assert.equal(store.node(3), undefined);
  });
  test('removing an open row forgets what was under it', () => {
    const store = twoLayers();
    store.open(1);
    store.applyPage({ parent: 1, offset: 0, total: 1, nodes: [path(3, 1, 'A')] });
    store.applyDelta({ remove: [1], lists: [{ parent: 0, ids: [2], total: 1 }] });
    assert.equal(store.node(3), undefined);
    assert.equal(store.isOpen(1), false);
    assert.deepEqual(names(store.rows()), ['Layer 1']);
  });
  test('rows under a hidden or locked row say so', () => {
    const store = twoLayers();
    store.applyDelta({ upsert: [{ ...layer(1, 'Layer 2', 1), visible: false, locked: true }] });
    store.open(1);
    store.applyPage({ parent: 1, offset: 0, total: 1, nodes: [path(3, 1, 'A')] });
    const [top, child, other] = store.rows();
    assert.deepEqual([top.hiddenBy, top.lockedBy], [false, false]);
    assert.deepEqual([child.hiddenBy, child.lockedBy, child.node.visible], [true, true, true]);
    assert.deepEqual([other.hiddenBy, other.lockedBy], [false, false]);
  });
  test('an edit shows at once, until a delta agrees', () => {
    const store = twoLayers();
    store.expect(2, { visible: false });
    assert.equal(store.node(2).visible, false);
    assert.equal(store.rows()[1].node.visible, false);
    // A delta about something else keeps it.
    store.applyDelta({ upsert: [{ ...layer(2, 'Layer 1'), childCount: 1 }] });
    assert.equal(store.node(2).visible, false);
    assert.equal(store.isExpected(2), true);
    store.applyDelta({ upsert: [{ ...layer(2, 'Layer 1'), visible: false }] });
    assert.equal(store.isExpected(2), false);
    assert.equal(store.node(2).visible, false);
  });
  test('settling an edit shows the row as sent', () => {
    const store = twoLayers();
    store.expect(1, { name: 'Art' });
    assert.equal(store.node(1).name, 'Art');
    assert.equal(store.settle(1), true);
    assert.equal(store.node(1).name, 'Layer 2');
    assert.equal(store.settle(1), false);
    // Nothing is expected of a row it does not hold, and a reset forgets all.
    store.expect(99, { name: 'x' });
    assert.equal(store.isExpected(99), false);
    store.expect(2, { locked: true });
    store.reset({ parent: 0, offset: 0, total: 1, nodes: [layer(2, 'Layer 1')] });
    assert.equal(store.node(2).locked, false);
  });
  test('a list for a row it does not hold is ignored', () => {
    const store = twoLayers();
    store.applyDelta({ lists: [{ parent: 99, ids: [1], total: 1 }] });
    assert.deepEqual(names(store.rows()), ['Layer 2', 'Layer 1']);
  });
  test('ten thousand rows flatten quickly', () => {
    const store = createTreeStore();
    store.reset({ parent: 0, offset: 0, total: 1, nodes: [layer(1, 'Big', 10000)] });
    store.open(1);
    const kids = [];
    for (let i = 0; i < 10000; i++) kids.push(path(i + 2, 1, `<Path> ${i}`));
    store.applyPage({ parent: 1, offset: 0, total: 10000, nodes: kids });
    const start = performance.now();
    const rows = store.rows();
    const ms = performance.now() - start;
    assert.equal(rows.length, 10001);
    assert.ok(ms < 20, `${ms.toFixed(2)} ms`);
  });
});

describe('the virtual list', () => {
  test('draws the rows in view and ten more each side', () => {
    assert.deepEqual(windowFor({ scrollTop: 0, viewport: 240, rowHeight: 24, count: 1000 }), { first: 0, last: 20, top: 0 });
    assert.deepEqual(windowFor({ scrollTop: 2400, viewport: 240, rowHeight: 24, count: 1000 }), { first: 90, last: 120, top: 2160 });
    assert.deepEqual(windowFor({ scrollTop: 23900, viewport: 240, rowHeight: 24, count: 1000 }), { first: 985, last: 1000, top: 23640 });
    assert.deepEqual(windowFor({ scrollTop: 0, viewport: 240, rowHeight: 24, count: 0 }), { first: 0, last: 0, top: 0 });
  });
  test('the content is every row and the room after the last', () => {
    assert.equal(contentHeight(100, 24, 120), 2520);
    assert.equal(contentHeight(0, 24, 120), 120);
  });
  test('the wheel, in pixels, times the multiplier', () => {
    assert.equal(wheelPixels({ deltaY: 100, deltaMode: 0 }, { multiplier: 2, rowHeight: 24, viewport: 400 }), 200);
    assert.equal(wheelPixels({ deltaY: 3, deltaMode: 1 }, { multiplier: 1, rowHeight: 24, viewport: 400 }), 72);
    assert.equal(wheelPixels({ deltaY: -1, deltaMode: 2 }, { multiplier: 1.5, rowHeight: 24, viewport: 400 }), -600);
  });
  test('scrolling a row into view', () => {
    assert.equal(scrollToShow(5, { scrollTop: 0, viewport: 240, rowHeight: 24 }), 0);
    assert.equal(scrollToShow(20, { scrollTop: 0, viewport: 240, rowHeight: 24 }), 264);
    assert.equal(scrollToShow(2, { scrollTop: 240, viewport: 240, rowHeight: 24 }), 48);
  });
});

describe('the selection', () => {
  // Layer 2 (1) open over A (3), B (4), C (5) and a Show more row; Layer 1 (2).
  const rows = [
    { node: { id: 1 } }, { node: { id: 3 } }, { node: { id: 4 } }, { node: { id: 5 } },
    { more: { parent: 1, shown: 3, total: 9 } }, { node: { id: 2 } },
  ];
  test('a range runs between two rows, the clicked one last, past Show more', () => {
    assert.deepEqual(rangeIds(rows, 3, 2), [3, 4, 5, 2]);
    assert.deepEqual(rangeIds(rows, 5, 1), [5, 4, 3, 1]);
    assert.deepEqual(rangeIds(rows, 4, 4), [4]);
    assert.deepEqual(rangeIds(rows, 99, 4), [4]);
    assert.deepEqual(rangeIds(rows, 4, 99), []);
  });
  test('a click replaces; Ctrl toggles; Shift takes the range; both add it', () => {
    assert.deepEqual(clickSelection({ rows, clickedId: 4, anchorId: 1 }), { mode: 'replace', ids: [4], anchor: 4 });
    assert.deepEqual(clickSelection({ rows, clickedId: 4, anchorId: 1, toggle: true }), { mode: 'toggle', ids: [4], anchor: 4 });
    assert.deepEqual(clickSelection({ rows, clickedId: 4, anchorId: 1, shift: true }), { mode: 'replace', ids: [1, 3, 4], anchor: 1 });
    assert.deepEqual(clickSelection({ rows, clickedId: 4, anchorId: 1, shift: true, toggle: true }),
      { mode: 'add', ids: [1, 3, 4], anchor: 1 });
    // With nothing clicked before, Shift-click is a plain click.
    assert.deepEqual(clickSelection({ rows, clickedId: 4, anchorId: null, shift: true }), { mode: 'replace', ids: [4], anchor: 4 });
  });
  test('what shows before the core answers', () => {
    const now = new Set([1, 3]);
    assert.deepEqual([...expectedSelection(now, { mode: 'replace', ids: [4] })], [4]);
    assert.deepEqual([...expectedSelection(now, { mode: 'add', ids: [4, 5] })].sort(), [1, 3, 4, 5]);
    assert.deepEqual([...expectedSelection(now, { mode: 'toggle', ids: [3] })], [1]);
    assert.deepEqual([...expectedSelection(now, { mode: 'toggle', ids: [5] })].sort(), [1, 3, 5]);
    assert.deepEqual([...now].sort(), [1, 3]); // left as it was
  });
  test('a change on the canvas scrolls to the first marked row, unless one is in view', () => {
    const many = Array.from({ length: 100 }, (_, i) => ({ node: { id: i + 1 } }));
    const view = { scrollTop: 0, viewport: 240, rowHeight: 24 }; // rows 0 to 9
    assert.equal(scrollForMarked(many, (id) => id === 51, view), 50 * 24 - 240 + 24); // index 50, at the foot
    assert.equal(scrollForMarked(many, (id) => id === 51 || id === 3, view), null);
    assert.equal(scrollForMarked(many, () => false, view), null);
    assert.equal(scrollForMarked(many, (id) => id === 2, { ...view, scrollTop: 24 * 50 }), 24);
  });
});

describe('dragging rows', () => {
  // Notes (1); Art (2) open over Pair (7, a group, open: 8), Dot (10), Logo (11); Base (14).
  const nodes = new Map([
    [1, { id: 1, parent: 0, kind: 'layer' }], [2, { id: 2, parent: 0, kind: 'layer' }],
    [7, { id: 7, parent: 2, kind: 'group' }], [8, { id: 8, parent: 7, kind: 'path' }],
    [10, { id: 10, parent: 2, kind: 'path' }], [11, { id: 11, parent: 2, kind: 'path' }],
    [14, { id: 14, parent: 0, kind: 'layer' }],
  ]);
  const rows = [
    { node: nodes.get(1), depth: 0 }, { node: nodes.get(2), depth: 0 }, { node: nodes.get(7), depth: 1 },
    { node: nodes.get(8), depth: 2 }, { node: nodes.get(10), depth: 1 }, { node: nodes.get(11), depth: 1 },
    { more: { parent: 2, shown: 4, total: 9 }, depth: 1 }, { node: nodes.get(14), depth: 0 },
  ];
  const parentOf = (id) => (nodes.get(id) || {}).parent || 0;
  const nodeOf = (id) => nodes.get(id);
  const open = new Set([2, 7]);
  const at = (y, dragged = [10]) => dropAt({ rows, y, rowHeight: 20, dragged, parentOf, isOpen: (id) => open.has(id) });

  test('a drag moves the selected rows when it starts on one, top first, none inside another', () => {
    assert.deepEqual(draggedIds({ rows, grabbed: 10, selected: new Set([11, 10]), parentOf }), [10, 11]);
    assert.deepEqual(draggedIds({ rows, grabbed: 14, selected: new Set([11, 10]), parentOf }), [14]);
    assert.deepEqual(draggedIds({ rows, grabbed: 7, selected: new Set([7, 8, 11]), parentOf }), [7, 11]);
  });
  test('the drop: above or below a leaf, into the middle of a layer or group', () => {
    assert.deepEqual(at(5 * 20 + 4), { target: 11, place: 'above', index: 5, depth: 1 });
    assert.deepEqual(at(5 * 20 + 15), { target: 11, place: 'below', index: 5, depth: 1 });
    assert.equal(at(0 * 20 + 3).place, 'above');
    assert.equal(at(0 * 20 + 10).place, 'into');
    assert.equal(at(0 * 20 + 18).place, 'below'); // a closed layer
    // Just under an open row with its children showing: its top inside.
    assert.deepEqual(at(2 * 20 + 18, [11]), { target: 7, place: 'into', index: 2, depth: 1 });
  });
  test('no drop on a Show more row, a dragged row or inside one', () => {
    assert.equal(at(6 * 20 + 10), null);
    assert.equal(at(4 * 20 + 10), null); // Dot itself
    assert.equal(at(3 * 20 + 10, [7]), null); // inside Pair, which is dragged
  });
  test('above the first row, and past the last under the last top-level one', () => {
    assert.deepEqual(at(-5), { target: 1, place: 'above', index: 0, depth: 0 });
    assert.deepEqual(at(40 * 20), { target: 14, place: 'below', index: 7, depth: 0 });
  });
  test('what the panel refuses at once', () => {
    assert.equal(dropProblem({ drop: { target: 1, place: 'above' }, dragged: [10], nodeOf }), 'Objects go inside a layer.');
    assert.equal(dropProblem({ drop: { target: 1, place: 'above' }, dragged: [14], nodeOf }), null);
    assert.equal(dropProblem({ drop: { target: 7, place: 'into' }, dragged: [14], nodeOf }), 'A layer cannot go inside a group.');
    assert.equal(dropProblem({ drop: { target: 7, place: 'into' }, dragged: [10], nodeOf }), null);
    nodes.get(2).locked = true;
    assert.equal(dropProblem({ drop: { target: 10, place: 'below' }, dragged: [14], nodeOf }), 'That layer or group is locked.');
    assert.equal(dropProblem({ drop: { target: 2, place: 'into' }, dragged: [14], nodeOf }), 'That layer or group is locked.');
    delete nodes.get(2).locked;
  });
  test('the list scrolls at its edges, faster nearer them', () => {
    assert.equal(edgeSpeed(200, 400), 0);
    assert.ok(edgeSpeed(2, 400) < edgeSpeed(30, 400) && edgeSpeed(30, 400) < 0);
    assert.ok(edgeSpeed(398, 400) > edgeSpeed(370, 400) && edgeSpeed(370, 400) > 0);
    assert.equal(edgeSpeed(-50, 400), -20);
  });
});

describe('the keys the panel keeps', () => {
  const key = (k, extra = {}) => ({ key: k, code: `Key${k.toUpperCase()}`, ctrlKey: true, target: { tagName: 'DIV' }, ...extra });
  test('Ctrl+C, X, V and A run Copy, Cut, Paste and Select All', () => {
    assert.deepEqual(['c', 'x', 'v', 'a'].map((k) => keptCommand(key(k))), ['copy', 'cut', 'paste', 'selectall']);
    assert.equal(keptCommand(key('C')), 'copy'); // with Caps Lock on
  });
  test('any other key, or another modifier held, goes on to Illustrator', () => {
    assert.equal(keptCommand(key('z')), null);
    assert.equal(keptCommand(key('g')), null);
    assert.equal(keptCommand(key('v', { shiftKey: true })), null); // Paste in Place reaches Illustrator itself
    assert.equal(keptCommand(key('v', { altKey: true, shiftKey: true })), null);
    assert.equal(keptCommand(key('c', { ctrlKey: false })), null);
    assert.equal(keptCommand(key('c', { metaKey: true })), null);
    assert.equal(keptCommand(null), null);
  });
  test('a text box keeps them for its own text', () => {
    assert.equal(keptCommand(key('c', { target: { tagName: 'INPUT' } })), null);
    assert.equal(keptCommand(key('v', { target: { tagName: 'textarea' } })), null);
    assert.equal(keptCommand(key('a', { target: { tagName: 'DIV', isContentEditable: true } })), null);
  });
  test('Cmd on macOS, and Ctrl there is not it', () => {
    assert.equal(keptCommand(key('c', { ctrlKey: false, metaKey: true }), true), 'copy');
    assert.equal(keptCommand(key('c'), true), null);
  });
  test("another keyboard layout: the key in the letter's place", () => {
    assert.equal(keptCommand({ key: 'с', code: 'KeyC', ctrlKey: true, target: null }), 'copy');
    assert.equal(keptCommand({ key: 'ж', code: 'Semicolon', ctrlKey: true, target: null }), null);
  });
  test("CEP is asked for the four, with the system's key codes", () => {
    assert.deepEqual(keptKeys(false), [
      { keyCode: 65, ctrlKey: true }, { keyCode: 67, ctrlKey: true }, { keyCode: 86, ctrlKey: true }, { keyCode: 88, ctrlKey: true },
    ]);
    assert.deepEqual(keptKeys(true).map((k) => [k.keyCode, k.metaKey]), [[0, true], [8, true], [9, true], [7, true]]);
  });
});
