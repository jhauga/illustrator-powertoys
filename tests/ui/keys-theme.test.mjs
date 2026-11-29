import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { canonicalKey, createKeyCapture, displayName, formatCombo, isModifier, sameCombo } from '../../ui/shared/keys.js';
import { luminance, resolveTheme } from '../../ui/shared/kit/theme.js';
import { keepKeys, tabKeys } from '../../ui/shared/cep.js';

describe('key names', () => {
  test('modifiers are canonical on both systems', () => {
    assert.equal(canonicalKey({ key: 'Control', code: 'ControlLeft' }, 'windows'), 'Ctrl');
    assert.equal(canonicalKey({ key: 'Shift', code: 'ShiftRight' }, 'macos'), 'Shift');
    assert.equal(canonicalKey({ key: 'Alt', code: 'AltLeft' }, 'macos'), 'Alt');
    assert.equal(canonicalKey({ key: 'Meta', code: 'MetaLeft' }, 'macos'), 'Cmd');
    assert.equal(canonicalKey({ key: 'Meta', code: 'MetaLeft' }, 'windows'), null); // the system owns it
  });

  test('keys are named by position, not by the layout', () => {
    assert.equal(canonicalKey({ key: 'q', code: 'KeyA' }, 'windows'), 'A'); // AZERTY
    assert.equal(canonicalKey({ key: '&', code: 'Digit1' }, 'windows'), '1');
    assert.equal(canonicalKey({ key: 'F12', code: 'F12' }, 'windows'), 'F12');
    assert.equal(canonicalKey({ key: ' ', code: 'Space' }, 'windows'), 'Space');
    assert.equal(canonicalKey({ key: 'ArrowUp', code: 'ArrowUp' }, 'windows'), 'Up');
    assert.equal(canonicalKey({ key: ',', code: 'Comma' }, 'windows'), ',');
    assert.equal(canonicalKey({ key: 'Unidentified', code: 'IntlRo' }, 'windows'), null);
  });

  test('names shown follow the system', () => {
    assert.equal(displayName('Ctrl', 'macos'), 'Control');
    assert.equal(displayName('Alt', 'macos'), 'Option');
    assert.equal(displayName('Cmd', 'macos'), 'Command');
    assert.equal(displayName('Ctrl', 'windows'), 'Ctrl');
    assert.equal(formatCombo(['Shift', 'Ctrl'], 'windows'), 'Shift + Ctrl');
    assert.equal(formatCombo(['Shift', 'Ctrl'], 'macos'), 'Shift + Control');
    assert.equal(formatCombo([], 'windows'), '');
  });

  test('matching ignores order', () => {
    assert.ok(sameCombo(['Shift', 'Ctrl'], ['Ctrl', 'Shift']));
    assert.ok(!sameCombo(['Shift', 'Ctrl'], ['Ctrl']));
    assert.ok(!sameCombo(['Ctrl', 'Ctrl'], ['Ctrl', 'Shift']));
    assert.ok(isModifier('Cmd') && !isModifier('A'));
  });
});

describe('theme', () => {
  const skin = (v) => ({ panelBackgroundColor: { color: { red: v, green: v, blue: v } } });

  test("Illustrator's four brightness levels", () => {
    assert.equal(resolveTheme('followIllustrator', skin(0x32)), 'dark');
    assert.equal(resolveTheme('followIllustrator', skin(0x53)), 'dark');
    assert.equal(resolveTheme('followIllustrator', skin(0xb8)), 'light');
    assert.equal(resolveTheme('followIllustrator', skin(0xf0)), 'light');
  });

  test('a choice in settings wins; no skin information means dark', () => {
    assert.equal(resolveTheme('light', skin(0x32)), 'light');
    assert.equal(resolveTheme('dark', skin(0xf0)), 'dark');
    assert.equal(resolveTheme('followIllustrator', null), 'dark');
  });

  test('luminance', () => {
    assert.equal(luminance({ r: 0, g: 0, b: 0 }), 0);
    assert.ok(Math.abs(luminance({ r: 255, g: 255, b: 255 }) - 1) < 1e-9);
  });
});

describe('the key-capture box', () => {
  const down = (capture, key, code = key) => capture.keydown({ key, code });
  const up = (capture, key, code = key) => capture.keyup({ key, code });

  test('keys are kept in the order pressed and stored when all are released', () => {
    const c = createKeyCapture({ platform: 'windows' });
    down(c, 'Shift', 'ShiftLeft');
    down(c, 'Control', 'ControlLeft');
    assert.equal(down(c, 'p', 'KeyP').action, 'none');
    assert.equal(up(c, 'p', 'KeyP').action, 'none');
    assert.equal(up(c, 'Shift', 'ShiftLeft').action, 'none');
    const done = up(c, 'Control', 'ControlLeft');
    assert.equal(done.action, 'commit');
    assert.deepEqual(done.keys, ['Shift', 'Ctrl', 'P']);
    assert.deepEqual(c.keys, []);
  });

  test('Enter stores at once; Esc cancels; Backspace clears', () => {
    const c = createKeyCapture({ platform: 'windows' });
    down(c, 'Alt', 'AltLeft');
    down(c, 'F5');
    const enter = down(c, 'Enter');
    assert.equal(enter.action, 'commit');
    assert.deepEqual(enter.keys, ['Alt', 'F5']);
    down(c, 'Control', 'ControlLeft');
    assert.equal(down(c, 'Escape').action, 'cancel');
    assert.equal(down(c, 'Backspace').action, 'clear');
  });

  test('key repeats change nothing', () => {
    const c = createKeyCapture({ platform: 'windows' });
    down(c, 'Control', 'ControlLeft');
    assert.deepEqual(c.keydown({ key: 'Control', code: 'ControlLeft', repeat: true }).keys, ['Ctrl']);
  });

  test('modifiersOnly refuses other keys, and Backspace only starts over', () => {
    const c = createKeyCapture({ platform: 'windows', modifiersOnly: true });
    down(c, 'Control', 'ControlLeft');
    const letter = down(c, 'a', 'KeyA');
    assert.equal(letter.message, 'Modifier keys only');
    assert.deepEqual(letter.keys, ['Ctrl']);
    up(c, 'a', 'KeyA');
    assert.deepEqual(up(c, 'Control', 'ControlLeft').keys, ['Ctrl']);
    assert.equal(down(c, 'Backspace').action, 'none');
  });

  test('requireKey waits for a key besides the modifiers; a second key replaces the first', () => {
    const c = createKeyCapture({ platform: 'windows', requireKey: true });
    down(c, 'Control', 'ControlLeft');
    const only = up(c, 'Control', 'ControlLeft');
    assert.equal(only.action, 'none');
    assert.equal(only.message, 'Add a key besides the modifiers');
    down(c, 'Control', 'ControlLeft');
    down(c, 'k', 'KeyK');
    down(c, 'j', 'KeyJ');
    up(c, 'k', 'KeyK');
    up(c, 'j', 'KeyJ');
    assert.deepEqual(up(c, 'Control', 'ControlLeft').keys, ['Ctrl', 'J']);
  });

  test('the Windows key is refused, with a reason', () => {
    const c = createKeyCapture({ platform: 'windows' });
    const win = down(c, 'Meta', 'MetaLeft');
    assert.equal(win.action, 'none');
    assert.match(win.message, /Windows key/);
    const mac = createKeyCapture({ platform: 'macos' });
    down(mac, 'Meta', 'MetaLeft');
    assert.deepEqual(up(mac, 'Meta', 'MetaLeft').keys, ['Cmd']);
  });
});

describe('keys kept from Illustrator', () => {
  test("Tab and Shift+Tab, with each system's key code", () => {
    assert.deepEqual(tabKeys('Win32'), [{ keyCode: 9 }, { keyCode: 9, shiftKey: true }]);
    assert.deepEqual(tabKeys('MacIntel'), [{ keyCode: 48 }, { keyCode: 48, shiftKey: true }]);
  });

  test('asked of CEP as JSON; nothing to ask outside Illustrator', () => {
    const asked = [];
    const native = { registerKeyEventsInterest: (json) => { asked.push(JSON.parse(json)); return true; } };
    assert.equal(keepKeys(native, tabKeys('Win32')), true);
    assert.deepEqual(asked, [[{ keyCode: 9 }, { keyCode: 9, shiftKey: true }]]);
    assert.equal(keepKeys(null, tabKeys('Win32')), false);
    assert.equal(keepKeys({}, tabKeys('Win32')), false);
  });
});
