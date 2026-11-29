import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import {
  arrangeEntries, cleanList, createPatcher, errorFor, expandFolder, formatNumber, isVisible, normalizeHex, parseNumber,
} from '../../ui/settings/form-state.js';

function manualTimers() {
  let next = 1;
  const timeouts = new Map();
  return {
    setTimeout(fn, ms) { const id = next++; timeouts.set(id, { fn, ms }); return id; },
    clearTimeout(id) { timeouts.delete(id); },
    fire() { const all = [...timeouts.values()]; timeouts.clear(); all.forEach((t) => t.fn()); },
    get pending() { return timeouts.size; },
    get delays() { return [...timeouts.values()].map((t) => t.ms); },
  };
}

const settle = () => new Promise((resolve) => setImmediate(resolve));

describe('which entries show', () => {
  const schema = [
    { key: 'mode', type: 'enum' },
    { key: 'keys', type: 'keyCombo', visibleWhen: { mode: 'modifier' } },
    { key: 'either', type: 'boolean', visibleWhen: { mode: ['a', 'b'] } },
    { key: 'beta', type: 'boolean', experimental: true },
    { key: 'color', type: 'color', advanced: true },
  ];

  test('visibleWhen takes a value or a list of values', () => {
    assert.equal(isVisible(schema[1], { mode: 'modifier' }), true);
    assert.equal(isVisible(schema[1], { mode: 'acceleration' }), false);
    assert.equal(isVisible(schema[2], { mode: 'b' }), true);
    assert.equal(isVisible(schema[2], { mode: 'c' }), false);
    assert.equal(isVisible(schema[0], {}), true);
  });

  test('experimental entries need showExperimental; advanced ones go apart', () => {
    const off = arrangeEntries(schema);
    assert.deepEqual(off.main.map((e) => e.key), ['mode', 'keys', 'either']);
    assert.deepEqual(off.advanced.map((e) => e.key), ['color']);
    const on = arrangeEntries(schema, { showExperimental: true });
    assert.deepEqual(on.main.map((e) => e.key), ['mode', 'keys', 'either', 'beta']);
  });
});

describe('typed values', () => {
  test('numbers, with text that is not one sent as typed', () => {
    assert.equal(parseNumber('2.5'), 2.5);
    assert.equal(parseNumber(' 3 '), 3);
    assert.equal(parseNumber('2,75'), 2.75);
    assert.equal(parseNumber('.5'), 0.5);
    assert.equal(parseNumber('abc'), 'abc');
    assert.equal(parseNumber(''), '');
    assert.equal(formatNumber(2.25), '2.25');
    assert.equal(formatNumber(0.1 + 0.2), '0.3');
    assert.equal(formatNumber(undefined), '');
  });

  test('hex colors are normalized', () => {
    assert.equal(normalizeHex('#1a2b3c'), '#1A2B3C');
    assert.equal(normalizeHex('1A2B3C'), '#1A2B3C');
    assert.equal(normalizeHex('#abc'), '#AABBCC');
    assert.equal(normalizeHex('red'), 'red');
  });

  test('list items are trimmed and empty ones dropped', () => {
    assert.deepEqual(cleanList([' Brand * ', '', '  ', 'Logo']), ['Brand *', 'Logo']);
  });

  test('the folder chooser starts in the documents folder', () => {
    assert.equal(expandFolder('{documents}/Illustrator PowerToys', 'C:\\Users\\you\\Documents'),
      'C:\\Users\\you\\Documents\\Illustrator PowerToys');
    assert.equal(expandFolder('{documents}/Snapshots', '/Users/you/Documents'), '/Users/you/Documents/Snapshots');
    assert.equal(expandFolder('D:\\Backups', 'C:\\Users\\you\\Documents'), 'D:\\Backups');
  });

  test('a refused patch names its field', () => {
    const one = { code: 'invalid', message: 'Speed must be at most 5 x', path: 'speed' };
    assert.equal(errorFor('speed', one), 'Speed must be at most 5 x');
    assert.equal(errorFor('mode', one), '');
    const several = { code: 'invalid', message: 'first', path: 'a', details: [{ path: 'a', message: 'A' }, { path: 'b', message: 'B' }] };
    assert.equal(errorFor('b', several), 'B');
    assert.equal(errorFor('x', { code: 'timeout', message: 'no answer' }), 'no answer');
  });
});

describe('live apply', () => {
  test('each field is sent alone, 300 ms after its last change', async () => {
    const timers = manualTimers();
    const sent = [];
    const results = [];
    const patcher = createPatcher({
      timers,
      send: async (patch) => { sent.push(patch); return { values: patch }; },
      onResult: (key, error) => results.push([key, error]),
    });
    patcher.set('greeting', 'H');
    patcher.set('greeting', 'Hi');
    patcher.set('speed', 3);
    assert.deepEqual(timers.delays, [300, 300]);
    assert.equal(sent.length, 0);
    assert.equal(patcher.busy, true);
    timers.fire();
    await settle();
    assert.deepEqual(sent, [{ greeting: 'Hi' }, { speed: 3 }]);
    assert.deepEqual(results, [['greeting', null], ['speed', null]]);
    assert.equal(patcher.busy, false);
  });

  test('a refused value is reported for its field only', async () => {
    const timers = manualTimers();
    const results = [];
    const patcher = createPatcher({
      timers,
      send: async (patch) => {
        if ('speed' in patch) throw Object.assign(new Error('Speed must be at most 5 x'), { code: 'invalid', path: 'speed' });
        return { values: patch };
      },
      onResult: (key, error) => results.push([key, error ? error.message : null]),
    });
    patcher.set('speed', 9);
    patcher.set('greeting', 'Hi');
    await patcher.flush();
    assert.deepEqual(results, [['speed', 'Speed must be at most 5 x'], ['greeting', null]]);
    assert.equal(timers.pending, 0);
  });

  test('switches apply at once; cancel drops what waits', async () => {
    const timers = manualTimers();
    const sent = [];
    const patcher = createPatcher({ timers, send: async (patch) => { sent.push(patch); return {}; } });
    await patcher.setNow('showCount', false);
    assert.deepEqual(sent, [{ showCount: false }]);
    patcher.set('greeting', 'Hi');
    patcher.cancel();
    timers.fire();
    await settle();
    assert.equal(sent.length, 1);
  });

  test('busy while a patch is on its way', async () => {
    let finish;
    const patcher = createPatcher({ timers: manualTimers(), send: () => new Promise((resolve) => { finish = resolve; }) });
    const done = patcher.setNow('mode', 'fancy');
    await settle();
    assert.equal(patcher.busy, true);
    finish({});
    await done;
    assert.equal(patcher.busy, false);
  });
});
