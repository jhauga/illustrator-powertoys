import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { matchPositions, matchScore, search } from '../../ui/command-palette/fuzzy.js';

const commands = [
  { id: 'newLayer', title: 'New Layer', path: 'Layers panel menu' },
  { id: 'new', title: 'New...', path: 'File' },
  { id: 'ruler', title: 'Show Rulers', path: 'View > Rulers' },
  { id: 'selectall', title: 'All', path: 'Select' },
  { id: 'deselectall', title: 'Deselect', path: 'Select' },
  { id: 'outline', title: 'Outline', path: 'View' },
  { id: 'OffsetPath v22', title: 'Outline Stroke', path: 'Object > Path' },
  { id: 'group', title: 'Group', path: 'Object' },
  { id: 'ungroup', title: 'Ungroup', path: 'Object' },
  { id: 'lockAll', title: 'Lock All Layers', path: 'Object > Lock' },
];

const titles = (results) => results.map((r) => r.command.title);

describe('a match', () => {
  test('needs every letter, in order', () => {
    assert.ok(matchScore('rul', 'Show Rulers') > 0);
    assert.equal(matchScore('lur', 'Show Rulers'), 0);
    assert.equal(matchScore('rulersx', 'Show Rulers'), 0);
    assert.equal(matchScore('', 'Show Rulers'), 0);
  });
  test('word starts count more, so initials work', () => {
    assert.ok(matchScore('nl', 'New Layer') > matchScore('nl', 'Unlink'));
    assert.ok(matchScore('os', 'Outline Stroke') > matchScore('os', 'Ghost Copies'));
  });
  test('a prefix and letters in a row beat scattered ones', () => {
    assert.ok(matchScore('out', 'Outline') > matchScore('out', 'Object Underline Text'));
    assert.ok(matchScore('group', 'Group') > matchScore('group', 'Ungroup'));
  });
  test('the places of the letters, for showing them', () => {
    assert.deepEqual(matchPositions('nl', 'New Layer'), [0, 4]);
    assert.deepEqual(matchPositions('rul', 'Show Rulers'), [5, 6, 7]);
    assert.deepEqual(matchPositions('zz', 'Show Rulers'), []);
  });
});

describe('search', () => {
  test('ranks the closest title first', () => {
    assert.equal(titles(search(commands, 'nl'))[0], 'New Layer');
    assert.equal(titles(search(commands, 'group'))[0], 'Group');
    assert.equal(titles(search(commands, 'outline'))[0], 'Outline');
    assert.equal(titles(search(commands, 'os'))[0], 'Outline Stroke');
  });
  test('the menu path counts, at a lower weight', () => {
    // "select all": only the path and title together have it
    assert.equal(titles(search(commands, 'select all'))[0], 'All');
    assert.ok(search(commands, 'view rulers').some((r) => r.command.id === 'ruler'));
    // a title match beats a path match
    const lock = search(commands, 'lock');
    assert.equal(titles(lock)[0], 'Lock All Layers');
  });
  test('recent commands come first among close scores', () => {
    const plain = search(commands, 'roup');
    const recent = search(commands, 'roup', { recents: ['ungroup'] });
    assert.notEqual(titles(plain)[0], 'Ungroup');
    assert.equal(titles(recent)[0], 'Ungroup');
    assert.equal(recent[0].recent, true);
  });
  test('an empty query lists the recent commands only, newest first', () => {
    assert.deepEqual(titles(search(commands, '  ', { recents: ['group', 'gone', 'ruler'] })), ['Group', 'Show Rulers']);
    assert.deepEqual(search(commands, ''), []);
  });
  test('at most max results', () => {
    assert.equal(search(commands, 'e', { max: 3 }).length, 3);
  });
  test('2,000 commands in under 5 ms', () => {
    const words = ['Show', 'Hide', 'New', 'Layer', 'Rulers', 'Grid', 'Guides', 'Outline', 'Stroke', 'Path', 'Group',
      'Select', 'All', 'Same', 'Fill', 'Color', 'Object', 'Arrange', 'Bring', 'Front', 'Send', 'Back', 'Lock', 'Text'];
    const many = [];
    for (let i = 0; i < 2000; i++) {
      const title = `${words[i % words.length]} ${words[(i * 7) % words.length]} ${words[(i * 13) % words.length]}`;
      many.push({ id: `c${i}`, title, path: `${words[(i * 3) % words.length]} > ${words[(i * 5) % words.length]}` });
    }
    for (let i = 0; i < 5; i++) search(many, 'sgr'); // warm up
    const times = [];
    for (const q of ['s', 'sg', 'show grid', 'nl', 'outline stroke', 'xyzq', 'bf', 'select same fill', 'arr', 'lock']) {
      const start = performance.now();
      search(many, q, { recents: ['c1', 'c2'] });
      times.push(performance.now() - start);
    }
    times.sort((a, b) => a - b);
    assert.ok(times[Math.floor(times.length / 2)] < 5, `median ${times[Math.floor(times.length / 2)].toFixed(2)} ms`);
  });
});
