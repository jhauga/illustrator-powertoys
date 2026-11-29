import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { BridgeError, createClient } from '../../ui/shared/bridge/client.js';
import { CSXS_EVENTS, makeRequest, parseMessage } from '../../ui/shared/bridge/envelope.js';
import { requestScript, scriptString } from '../../ui/shared/bridge/transport-script.js';

// A transport that records what is sent and lets the test answer.
function fakeTransport({ pollEvents = false } = {}) {
  const sent = [];
  let receiver = null;
  return {
    name: 'fake',
    pollEvents,
    sent,
    closed: false,
    send(text) { sent.push(JSON.parse(text)); },
    onMessage(fn) { receiver = fn; },
    close() { this.closed = true; },
    deliver(message) { receiver(typeof message === 'string' ? message : JSON.stringify(message)); },
  };
}

// Timers the test runs by hand.
function manualTimers() {
  let next = 1;
  const timeouts = new Map();
  const intervals = new Map();
  return {
    setTimeout(fn) { const id = next++; timeouts.set(id, fn); return id; },
    clearTimeout(id) { timeouts.delete(id); },
    setInterval(fn) { const id = next++; intervals.set(id, fn); return id; },
    clearInterval(id) { intervals.delete(id); },
    fireTimeouts() { const fns = [...timeouts.values()]; timeouts.clear(); fns.forEach((fn) => fn()); },
    fireIntervals() { [...intervals.values()].forEach((fn) => fn()); },
    get pendingTimeouts() { return timeouts.size; },
    get intervalCount() { return intervals.size; },
  };
}

const respond = (request, result) => ({ v: 1, kind: 'response', id: request.id, client: request.client, ok: true, result });

describe('envelopes', () => {
  test('requests carry the protocol, id, client and method', () => {
    assert.deepEqual(makeRequest('settings-1', 'settings', 'core.hello'),
      { v: 1, kind: 'request', id: 'settings-1', client: 'settings', method: 'core.hello', params: {} });
  });

  test('only protocol 1 responses and events are accepted', () => {
    assert.equal(parseMessage('not json'), null);
    assert.equal(parseMessage({ v: 2, kind: 'response', ok: true }), null);
    assert.equal(parseMessage({ v: 1, kind: 'request', method: 'x' }), null);
    assert.equal(parseMessage({ v: 1, kind: 'response' }), null);
    assert.equal(parseMessage({ v: 1, kind: 'event' }), null);
    assert.equal(parseMessage('{"v":1,"kind":"event","topic":"core.settingsChanged","payload":{}}').topic, 'core.settingsChanged');
  });

  test('the CSXS event names', () => {
    assert.equal(CSXS_EVENTS.request, 'com.illustratorpowertoys.bridge.request');
    assert.equal(CSXS_EVENTS.response, 'com.illustratorpowertoys.bridge.response');
    assert.equal(CSXS_EVENTS.event, 'com.illustratorpowertoys.bridge.event');
  });
});

describe('the bridge client', () => {
  test('a request resolves with its result', async () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    const answer = client.request('core.hello');
    const sent = transport.sent[0];
    assert.equal(sent.method, 'core.hello');
    assert.equal(sent.client, 'settings');
    assert.match(sent.id, /^settings-/);
    transport.deliver(respond(sent, { protocol: 1 }));
    assert.deepEqual(await answer, { protocol: 1 });
    assert.equal(client.pending, 0);
  });

  test('an error response rejects with its code and path', async () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    const answer = client.request('core.setSettings', { module: 'scroll-boost', patch: { multiplier: 9 } });
    const sent = transport.sent[0];
    transport.deliver({ v: 1, kind: 'response', id: sent.id, client: 'settings', ok: false,
      error: { code: 'invalid', message: 'multiplier must be between 1 and 5', path: 'multiplier' } });
    await assert.rejects(answer, (e) => e instanceof BridgeError && e.code === 'invalid' && e.path === 'multiplier');
  });

  test("another window's response, or an unknown id, is ignored", async () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    const answer = client.request('core.hello');
    const sent = transport.sent[0];
    transport.deliver({ ...respond(sent, 'wrong'), client: 'palette' });
    transport.deliver({ ...respond(sent, 'wrong'), id: 'settings-other' });
    transport.deliver('garbage');
    assert.equal(client.pending, 1);
    transport.deliver(respond(sent, 'right'));
    assert.equal(await answer, 'right');
  });

  test('a request with no answer times out', async () => {
    const transport = fakeTransport();
    const timers = manualTimers();
    const client = createClient({ transport, client: 'settings', timers });
    const answer = client.request('core.hello', {}, { timeoutMs: 2000 });
    timers.fireTimeouts();
    await assert.rejects(answer, (e) => e.code === 'timeout' && /2000 ms/.test(e.message));
    // A late answer after the timeout changes nothing.
    transport.deliver(respond(transport.sent[0], 'late'));
    assert.equal(client.pending, 0);
  });

  test('events fan out to their topic and to *, and a failing listener stops no one', () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    const got = [];
    client.on('core.settingsChanged', () => { throw new Error('listener bug'); });
    const off = client.on('core.settingsChanged', (payload) => got.push(['topic', payload.module]));
    client.on('*', (payload, envelope) => got.push(['all', envelope.topic]));
    transport.deliver({ v: 1, kind: 'event', topic: 'core.settingsChanged', payload: { module: 'color-copy' }, seq: 1 });
    assert.deepEqual(got, [['topic', 'color-copy'], ['all', 'core.settingsChanged']]);
    off();
    transport.deliver({ v: 1, kind: 'event', topic: 'core.settingsChanged', payload: { module: 'x' }, seq: 2 });
    assert.deepEqual(got.at(-1), ['all', 'core.settingsChanged']);
    assert.equal(got.length, 3);
  });

  test('an event seen twice is delivered once', () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    let count = 0;
    client.on('core.moduleStateChanged', () => count++);
    const event = { v: 1, kind: 'event', topic: 'core.moduleStateChanged', payload: {}, seq: 7 };
    transport.deliver(event);
    transport.deliver(event);
    assert.equal(count, 1);
  });

  test('a transport with no push channel polls core.poll', async () => {
    const transport = fakeTransport({ pollEvents: true });
    const timers = manualTimers();
    const client = createClient({ transport, client: 'palette', timers });
    const seen = [];
    client.on('core.documentChanged', (p) => seen.push(p.active));
    assert.equal(timers.intervalCount, 1);
    timers.fireIntervals();
    const poll = transport.sent[0];
    assert.equal(poll.method, 'core.poll');
    assert.deepEqual(poll.params, { after: 0 });
    transport.deliver(respond(poll, { events: [{ v: 1, kind: 'event', topic: 'core.documentChanged', payload: { active: 3 }, seq: 4 }], last: 4 }));
    await new Promise((r) => setImmediate(r));
    assert.deepEqual(seen, [3]);
    timers.fireIntervals();
    assert.deepEqual(transport.sent[1].params, { after: 4 });
    client.close();
    assert.equal(timers.intervalCount, 0);
  });

  test('closing rejects what is pending and closes the transport', async () => {
    const transport = fakeTransport();
    const client = createClient({ transport, client: 'settings', timers: manualTimers() });
    const answer = client.request('core.hello');
    client.close();
    await assert.rejects(answer, (e) => e.code === 'closed');
    assert.equal(transport.closed, true);
    await assert.rejects(client.request('core.hello'), (e) => e.code === 'closed');
  });
});

describe('the script transport', () => {
  test('requests become an ExtendScript sendScriptMessage call', () => {
    const text = JSON.stringify(makeRequest('a', 'settings', 'core.hello'));
    assert.equal(requestScript(text), `app.sendScriptMessage("IllustratorPowerToys", "ipt.request", ${JSON.stringify(text)})`);
  });

  test('strings are safe for ExtendScript, including the line separators', () => {
    const tricky = 'quote " backslash \\ newline \n sep \u2028 para \u2029 brand <Blue> & 1';
    const literal = scriptString(tricky);
    assert.ok(!literal.includes('\u2028') && !literal.includes('\u2029'));
    assert.equal(JSON.parse(literal), tricky);
  });
});

describe('bulk methods and the size limit', () => {
  test('methods marked bulk go over the bulk transport; answers come back from either', async () => {
    const main = fakeTransport();
    const bulk = fakeTransport();
    const client = createClient({ transport: main, bulkTransport: bulk, client: 'layers', timers: manualTimers() });
    client.setBulk(['custom-layers-panel.page']);
    const page = client.request('custom-layers-panel.page', { node: 1 });
    const hello = client.request('core.hello');
    assert.equal(bulk.sent.length, 1);
    assert.equal(bulk.sent[0].method, 'custom-layers-panel.page');
    assert.equal(main.sent.length, 1);
    assert.equal(main.sent[0].method, 'core.hello');
    bulk.deliver(respond(bulk.sent[0], { rows: [] }));
    main.deliver(respond(main.sent[0], { protocol: 1 }));
    assert.deepEqual(await page, { rows: [] });
    assert.deepEqual(await hello, { protocol: 1 });
    client.close();
    assert.equal(bulk.closed, true);
  });

  test('without a bulk transport everything goes over the main one', () => {
    const main = fakeTransport();
    const client = createClient({ transport: main, client: 'settings', timers: manualTimers() });
    client.setBulk(['custom-layers-panel.page']);
    client.request('custom-layers-panel.page').catch(() => {});
    assert.equal(main.sent.length, 1);
    client.close();
  });

  test('a request over the limit is refused before it is sent', async () => {
    const main = fakeTransport();
    const client = createClient({ transport: main, client: 'settings', timers: manualTimers(), maxRequestBytes: 1000 });
    await assert.rejects(client.request('core.log', { message: 'x'.repeat(2000) }),
      (error) => error instanceof BridgeError && error.code === 'invalid');
    // Characters outside ASCII count by their UTF-8 bytes.
    await assert.rejects(client.request('core.log', { message: 'é'.repeat(480) }),
      (error) => error.code === 'invalid');
    assert.equal(main.sent.length, 0);
    client.request('core.log', { message: 'small' }).catch(() => {});
    assert.equal(main.sent.length, 1);
    client.close();
  });
});
