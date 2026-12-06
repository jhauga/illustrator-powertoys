import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { POWER_RENAME, SETTINGS, SWITCHES, clickedId, menuXml, switchPatch } from '../../ui/custom-layers-panel/panel-menu.js';
import {
  MAX_NAME, compileFind, counterText, formatCase, nameProblem, parseCounter, parseReplace, planRename, renames, replaceName, scopeRows,
} from '../../ui/custom-layers-panel/power-rename.js';

const row = (id, kind, name, extra = {}) => ({ id, kind, name, unnamed: false, ...extra });
const names = (plan) => plan.items.map((i) => [i.from, i.to]);

describe('Power Rename: Find and Replace', () => {
  const rows = [row(1, 'layer', 'Sky blue'), row(2, 'path', 'blue Sky'), row(3, 'path', 'Grass')];

  test('plain text, the first match, any case', () => {
    const plan = planRename(rows, { find: 'sky', replace: 'Cloud' });
    assert.deepEqual(names(plan), [['Sky blue', 'Cloud blue'], ['blue Sky', 'blue Cloud']]);
    assert.equal(plan.changes, 2);
    assert.equal(plan.matched, 2);
  });
  test('case sensitive', () => {
    assert.deepEqual(names(planRename(rows, { find: 'sky', replace: 'Cloud', caseSensitive: true })), []);
    assert.equal(planRename(rows, { find: 'Sky', replace: 'Cloud', caseSensitive: true }).changes, 2);
  });
  test('the first match, or all of them', () => {
    const r = [row(1, 'path', 'a-b-c')];
    assert.deepEqual(names(planRename(r, { find: '-', replace: ' ' })), [['a-b-c', 'a b-c']]);
    assert.deepEqual(names(planRename(r, { find: '-', replace: ' ', matchAll: true })), [['a-b-c', 'a b c']]);
  });
  test('plain text is taken as typed, regular expression characters and all', () => {
    const r = [row(1, 'path', 'a.b (1)'), row(2, 'path', 'axb')];
    assert.deepEqual(names(planRename(r, { find: '.', replace: '_' })), [['a.b (1)', 'a_b (1)']]);
    assert.deepEqual(names(planRename(r, { find: '(1)', replace: '$1' })), [['a.b (1)', 'a.b $1']]);
  });
  test('a regular expression, with its groups', () => {
    const r = [row(1, 'path', 'Leaf 12'), row(2, 'path', 'Stem')];
    const plan = planRename(r, { find: '^(\\w+) (\\d+)$', replace: '$2 $1 $& $$', regex: true });
    assert.deepEqual(names(plan), [['Leaf 12', '12 Leaf Leaf 12 $']]);
  });
  test('$12 is group 1 and a 2 when there is no group 12, and a group that is not there stays as typed', () => {
    const r = [row(1, 'path', 'ab')];
    assert.deepEqual(names(planRename(r, { find: '(a)', replace: '$12', regex: true })), [['ab', 'a2b']]);
    assert.deepEqual(names(planRename(r, { find: 'a', replace: '[$3]', regex: true })), [['ab', '[$3]b']]);
  });
  test('an empty match moves on rather than looping', () => {
    const r = [row(1, 'path', 'ab')];
    assert.deepEqual(names(planRename(r, { find: 'x*', replace: '-', regex: true, matchAll: true })), [['ab', '-a-b-']]);
  });
  test('a regular expression that is not one is an error, said once', () => {
    const plan = planRename(rows, { find: '(', regex: true });
    assert.match(plan.error, /^Find is not a regular expression/);
    assert.equal(compileFind({ find: '(' }).error, undefined); // plain text
  });
  test('an empty Find is the whole name, replaced only when Replace has something', () => {
    assert.deepEqual(names(planRename(rows, { find: '', replace: '' })), []);
    assert.deepEqual(names(planRename(rows, { replace: 'Art' })).map((n) => n[1]), ['Art', 'Art', 'Art']);
  });
  test('replaceName says when Find is not in the name', () => {
    assert.equal(replaceName('Sky', /x/i, [{ text: 'y' }], 0), null);
  });
});

describe('Power Rename: numbering', () => {
  const rows = [row(1, 'layer', 'A'), row(2, 'layer', 'B'), row(3, 'layer', 'C')];

  test('${} counts from 1, top first', () => {
    assert.deepEqual(names(planRename(rows, { replace: 'Layer ${}' })).map((n) => n[1]), ['Layer 1', 'Layer 2', 'Layer 3']);
  });
  test('start, increment and padding, in any order', () => {
    const plan = planRename(rows, { replace: 'L${padding=3,increment=5,start=10}' });
    assert.deepEqual(plan.items.map((i) => i.to), ['L010', 'L015', 'L020']);
  });
  test('it counts only the rows Find is in', () => {
    const r = [row(1, 'path', 'leaf'), row(2, 'path', 'stem'), row(3, 'path', 'leaf')];
    assert.deepEqual(names(planRename(r, { find: 'leaf', replace: 'leaf ${}' })).map((n) => n[1]), ['leaf 1', 'leaf 2']);
  });
  test('the same number for each match in one name', () => {
    const r = [row(1, 'path', 'a a')];
    assert.deepEqual(names(planRename(r, { find: 'a', replace: '${}', matchAll: true })), [['a a', '1 1']]);
  });
  test('counters below zero, and the padding limit', () => {
    assert.equal(counterText({ start: 1, increment: -1, padding: 2 }, 3), '-02');
    assert.deepEqual(parseCounter(' start = 0 '), { start: 0, increment: 1, padding: 0 });
    assert.equal(parseCounter('padding=11'), null);
    assert.equal(parseCounter('start=1,start=2'), null);
    assert.equal(parseCounter('step=2'), null);
  });
  test('a ${ it cannot read is an error', () => {
    assert.match(planRename(rows, { replace: 'x${start=a}' }).error, /^Replace has a \$\{/);
    assert.match(parseReplace('x${').error, /cannot read/);
  });
  test('without a regular expression, $1 and $$ are text', () => {
    assert.deepEqual(parseReplace('$1$$', false).parts, [{ text: '$1$$' }]);
  });
});

describe('Power Rename: case', () => {
  test('lowercase, UPPERCASE, Capitalize Each Word and Title Case', () => {
    assert.equal(formatCase('the LORD of the rings', 'lower'), 'the lord of the rings');
    assert.equal(formatCase('the LORD of the rings', 'upper'), 'THE LORD OF THE RINGS');
    assert.equal(formatCase('the LORD of the rings', 'words'), 'The Lord Of The Rings');
    assert.equal(formatCase('the LORD of the rings', 'title'), 'The Lord of the Rings');
    assert.equal(formatCase('back to', 'title'), 'Back To');
    assert.equal(formatCase("don't-stop ÉTÉ", 'words'), "Don't-Stop Été");
    assert.equal(formatCase('As is', 'none'), 'As is');
  });
  test('the case alone renames named rows', () => {
    const plan = planRename([row(1, 'layer', 'sky'), row(2, 'layer', 'SKY')], { format: 'upper' });
    assert.deepEqual(names(plan), [['sky', 'SKY']]);
  });
});

describe('Power Rename: what can be renamed', () => {
  test('an unnamed object is named by Find and Replace, not by the case alone', () => {
    const r = [row(1, 'path', '<Path>', { unnamed: true }), row(2, 'path', 'Leaf')];
    assert.deepEqual(names(planRename(r, { format: 'upper' })), [['Leaf', 'LEAF']]);
    assert.deepEqual(names(planRename(r, { replace: 'Shape ${}' })), [['<Path>', 'Shape 1'], ['Leaf', 'Shape 2']]);
    assert.deepEqual(names(planRename(r, { find: '<Path>', replace: 'Dot' })), [['<Path>', 'Dot']]);
  });
  test("a layer needs a name; an object's empty name is its default again", () => {
    const r = [row(1, 'layer', 'Art'), row(2, 'path', 'Art')];
    const plan = planRename(r, { find: 'Art', replace: '' });
    assert.equal(plan.items[0].problem, 'A layer needs a name.');
    assert.equal(plan.items[1].problem, null);
    assert.equal(plan.changes, 1);
    assert.equal(plan.problems, 1);
    assert.deepEqual(renames(plan), [{ id: 2, name: '' }]);
  });
  test('too long, counted in UTF-8 bytes as the core counts', () => {
    assert.equal(nameProblem('path', 'a'.repeat(MAX_NAME)), null);
    assert.equal(nameProblem('path', 'a'.repeat(MAX_NAME + 1)), 'That name is too long.');
    assert.equal(nameProblem('path', 'é'.repeat(MAX_NAME / 2 + 1)), 'That name is too long.');
    assert.equal(nameProblem('path', 'a\nb'), 'A name is one line.');
  });
  test('the rows: those shown, the selected ones when asked, layers and objects', () => {
    const shown = [
      { node: { id: 1, kind: 'layer', name: 'Art' } },
      { node: { id: 2, kind: 'path', name: 'Leaf' } },
      { node: { id: 3, kind: 'group', name: '<Group>', unnamed: true } },
      { more: { parent: 1, shown: 2, total: 9 } },
      { node: { id: 4, kind: 'layer', name: 'End', decorative: true } },
      { node: { id: 5, kind: 'sublayer', name: 'Sub' } },
    ];
    const ids = (opts) => scopeRows(shown, opts).map((r) => r.id);
    assert.deepEqual(ids({ scope: 'all' }), [1, 2, 3, 5]);
    assert.deepEqual(ids({ scope: 'selected', selected: new Set([2, 4, 5]) }), [2, 5]);
    assert.deepEqual(ids({ scope: 'all', objects: false }), [1, 5]);
    assert.deepEqual(ids({ scope: 'all', layers: false }), [2, 3]);
    assert.equal(scopeRows(shown, { scope: 'all' })[2].unnamed, true);
  });
});

describe("the panel's menu", () => {
  test('Power Rename, the three switches as the settings say, and the settings', () => {
    const xml = menuXml({ dragCopyMovesDown: true }, { canRename: false });
    assert.match(xml, /^<Menu>.*<\/Menu>$/);
    assert.match(xml, new RegExp(`<MenuItem Id="${POWER_RENAME}" Label="Power Rename…" Enabled="false" Checked="false"/>`));
    assert.match(xml, /<MenuItem Id="dragCopyMovesDown" Label="Drag-n-Copy Layer Moves Down" Enabled="true" Checked="true"\/>/);
    assert.match(xml, /<MenuItem Id="groupKeepsTopName" Label="Group Keeps Top Layer Name" Enabled="true" Checked="false"\/>/);
    assert.match(xml, new RegExp(`Id="${SETTINGS}"`));
    assert.equal((xml.match(/Label="---"/g) || []).length, 2);
    assert.equal(SWITCHES.length, 3);
  });
  test('the item chosen, as CEP has sent it', () => {
    assert.equal(clickedId({ data: { menuId: 'settings', menuName: 'Panel Settings' } }), 'settings');
    assert.equal(clickedId({ data: '{"menuId":"powerRename","menuName":"x"}' }), 'powerRename');
    assert.equal(clickedId({ data: '<body><menuId>groupKeepsTopName</menuId><menuName>G</menuName></body>' }), 'groupKeepsTopName');
    assert.equal(clickedId({ data: '{not json' }), '');
    assert.equal(clickedId({}), '');
    assert.equal(clickedId(null), '');
  });
  test('a switch flips its setting; anything else is no switch', () => {
    assert.deepEqual(switchPatch('pathfinderKeepsTopName', {}), { pathfinderKeepsTopName: true });
    assert.deepEqual(switchPatch('pathfinderKeepsTopName', { pathfinderKeepsTopName: true }), { pathfinderKeepsTopName: false });
    assert.equal(switchPatch('powerRename', {}), null);
  });
  test('every switch is a boolean setting of the module, off by default', async () => {
    const { readFile } = await import('node:fs/promises');
    const manifest = JSON.parse(await readFile(new URL('../../modules/custom-layers-panel/module.json', import.meta.url), 'utf8'));
    for (const s of SWITCHES) {
      const setting = manifest.settings.find((x) => x.key === s.key);
      assert.ok(setting, s.key);
      assert.equal(setting.type, 'boolean');
      assert.equal(setting.default, false);
      assert.equal(setting.label, s.label);
    }
  });
});
