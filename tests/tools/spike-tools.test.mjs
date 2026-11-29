import assert from 'node:assert/strict';
import { describe, test } from 'node:test';

import { check, comboId, parseKys } from '../../modules/spike-probes/drivers/S2-shortcuts.mjs';
import { buildPlan, parseHeader, runsTwice, skipReason } from '../../modules/spike-probes/drivers/S2-catalog.mjs';
import { makeScrubber, scrubRecord } from '../../modules/spike-probes/drivers/collect-logs.mjs';
import { payloadOfBytes, summarize } from '../../ui/spikes/bench.js';

const BS = String.fromCharCode(92);

describe('the spike tools', () => {
  test('shortcut sets are read as modifier bits and key codes', () => {
    const kys = '/Menus { /group { /Context 0 /Modifiers 64 /Represent 71 /Key 71 } /none { /Context 0 /Modifiers 0 /Represent 0 /Key 0 } }';
    const taken = parseKys(kys);
    assert.deepEqual(taken.get('64:71'), ['group']);
    assert.equal(taken.size, 1); // a command without a key takes nothing
    assert.equal(comboId(['Ctrl', 'Shift', 'K']), '96:75');
    assert.equal(comboId(['Ctrl', 'Alt', 'Shift', 'Space']), '224:32');
    const [g, free] = check(kys, [['Ctrl', 'G'], ['Ctrl', 'Alt', '9']]);
    assert.equal(g.free, false);
    assert.equal(free.free, true);
    assert.equal(check(kys, [['Ctrl', 'Alt', 'Delete']])[0].reserved, true);
  });

  test('the command header is read into ids and menu paths', () => {
    const header = [
      '/** @ingroup MenuCommand', '\tObject:Group */', '#define kGroupCommandStr   "group"', '',
      '/** @ingroup MenuCommand', '\tHelp:Illustrator Help */', '#define kHelpCommandStr   "helpcontent"',
    ].join('\n');
    const commands = parseHeader(header);
    assert.deepEqual(commands.map((c) => [c.id, c.path, c.top]), [
      ['group', 'Object:Group', 'Object'],
      ['helpcontent', 'Help:Illustrator Help', 'Help'],
    ]);
    assert.equal(skipReason(commands[0]), null);
    assert.match(skipReason(commands[1]), /Help/);
    assert.match(skipReason({ id: 'save', path: 'File:Save', top: 'File' }), /saves/);
    assert.match(skipReason({ id: 'x', path: 'Object:Thing', top: 'Object' }, 'Thing...'), /dialog/);
    assert.equal(runsTwice({ top: 'View' }), true);
    assert.equal(runsTwice({ top: 'Object' }), false);
    const plan = buildPlan(commands, [{ name: 'group', commandId: 7, lookupError: 0, label: 'Group' }]);
    assert.equal(plan[0].commandId, 7);
    assert.equal(plan[0].label, 'Group');
    assert.equal(plan[1].commandId, 0);
  });

  test('collected logs lose the user folder, name and computer', () => {
    const home = ['C:', 'Users', 'someone'].join(BS);
    const scrub = makeScrubber({ home, user: 'someone', computer: 'DESK-42' });
    const plain = [home, 'Documents', 'Untitled-1.ai'].join(BS);
    assert.equal(scrub(plain), ['C:', 'Users', 'you', 'Documents', 'Untitled-1.ai'].join(BS));
    const json = JSON.stringify({ path: plain });
    assert.equal(JSON.parse(scrub(json)).path, ['C:', 'Users', 'you', 'Documents', 'Untitled-1.ai'].join(BS));
    assert.equal(scrub('C:/Users/someone/x'), 'C:/Users/you/x');
    assert.equal(scrub('user someone on DESK-42'), 'user you on computer');
    assert.equal(scrub('someoneelse'), 'someoneelse');
    assert.equal(JSON.parse(scrubRecord(JSON.stringify({ event: 'menuItem', text: 'Brand Poster.ai' }))).text, '<file name>');
    assert.equal(JSON.parse(scrubRecord(JSON.stringify({ event: 'menuItem', text: 'Group' }))).text, 'Group');
    assert.equal(scrub('Sign Out... (SOMEONE.ELSE@EXAMPLE.ORG)'), 'Sign Out... (someone@example.com)');
    const workspace = { event: 'menuItem', group: 'WorkspacesCustomMenuGroup', text: 'My Workspace' };
    assert.equal(JSON.parse(scrubRecord(JSON.stringify(workspace))).text, '<workspace>');
    const wheel = {
      event: 'wheel',
      under: [{ class: 'DroverLord - Window Class', text: '' }, { class: 'illustrator', text: 'Brand Poster.ai* @ 50 % (RGB/Preview) ' }],
      pointer: [{ target: [{ class: 'illustrator', text: 'Untitled-1 @ 24 % (RGB/Preview) ' }] }],
    };
    const scrubbed = JSON.parse(scrubRecord(JSON.stringify(wheel)));
    assert.equal(scrubbed.under[1].text, '<file name>* @ 50 % (RGB/Preview) ');
    assert.equal(scrubbed.pointer[0].target[0].text, 'Untitled-1 @ 24 % (RGB/Preview) ');
  });

  test('bench payloads have the asked UTF-8 size and the statistics are ordered', () => {
    for (const n of [1024, 65536]) assert.equal(new TextEncoder().encode(payloadOfBytes(n)).length, n);
    assert.match(payloadOfBytes(1024), /\u2028/);
    const s = summarize([5, 1, 4, 2, 3]);
    assert.deepEqual([s.n, s.min, s.median, s.max, s.mean], [5, 1, 3, 5, 3]);
    assert.ok(s.p95 >= s.median);
  });
});
