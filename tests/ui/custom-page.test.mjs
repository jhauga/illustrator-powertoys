import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { createPageApi, createPageLoader, pagePath } from '../../ui/settings/custom-page.js';
import { actionLabel, describeCleanup } from '../../ui/swatch-guard/settings-page.js';

describe('a module page path', () => {
  test('is a plain relative path to a .js file', () => {
    assert.equal(pagePath({ ui: { settingsPage: 'swatch-guard/settings-page.js' } }), 'swatch-guard/settings-page.js');
    assert.equal(pagePath({ ui: { settingsPage: 'page.js' } }), 'page.js');
  });
  test('anything else is no page', () => {
    for (const bad of ['../evil.js', '/abs.js', 'a\\b.js', 'page.mjs', 'Page.js', 'a//b.js', 'https://x/y.js', 7, '']) {
      assert.equal(pagePath({ ui: { settingsPage: bad } }), null, String(bad));
    }
    assert.equal(pagePath({ ui: {} }), null);
    assert.equal(pagePath({}), null);
    assert.equal(pagePath(null), null);
  });
});

describe('the page loader', () => {
  test('imports a page once', async () => {
    const asked = [];
    const loader = createPageLoader(async (path) => {
      asked.push(path);
      return { render() {} };
    });
    const [a, b] = await Promise.all([loader.load('x/page.js'), loader.load('x/page.js')]);
    assert.equal(a, b);
    assert.deepEqual(asked, ['x/page.js']);
  });
  test('refuses a module with no render', async () => {
    const loader = createPageLoader(async () => ({ draw() {} }));
    await assert.rejects(loader.load('x/page.js'), /exports no render/);
  });
});

describe('the page api', () => {
  test('passes requests through and ends its subscriptions on dispose', async () => {
    const live = new Set();
    const on = (topic, fn) => {
      const entry = { topic, fn };
      live.add(entry);
      return () => live.delete(entry);
    };
    const { api, dispose } = createPageApi({
      module: 'swatch-guard',
      request: async (method, params) => ({ method, params }),
      on,
      values: { action: 'quarantine' },
    });
    assert.equal(api.module, 'swatch-guard');
    assert.equal(api.settings.action, 'quarantine');
    assert.deepEqual(await api.request('swatch-guard.history'), { method: 'swatch-guard.history', params: {} });
    api.on('swatch-guard.changed', () => {});
    api.on('core.documentChanged', () => {});
    assert.equal(live.size, 2);
    dispose();
    assert.equal(live.size, 0);
    assert.throws(() => { api.extra = 1; }, TypeError);
  });
});

describe('Swatch Guard page words', () => {
  test('the action button', () => {
    assert.equal(actionLabel('quarantine', 'Swatch Guard', 2), 'Move 2 swatches into Swatch Guard');
    assert.equal(actionLabel('quarantine', 'Swatch Guard', 1), 'Move 1 swatch into Swatch Guard');
    assert.equal(actionLabel('remove', 'Swatch Guard', 3), 'Remove 3 swatches');
  });
  test('a cleanup in the history', () => {
    const d = describeCleanup({
      document: 'Logo.ai', time: '2026-11-29 08:12:00', action: 'quarantine', group: 'Swatch Guard', automatic: true,
      swatches: [{ name: 'Gradients 1' }, { name: 'Patterns 1' }],
    });
    assert.equal(d.title, 'Moved 2 swatches a library item added into Swatch Guard');
    assert.equal(d.detail, 'Logo.ai, 2026-11-29 08:12:00');
    assert.equal(d.names, 'Gradients 1, Patterns 1');
    assert.equal(d.undone, false);
    const r = describeCleanup({ document: 'Logo.ai', action: 'remove', automatic: false, undone: true, swatches: [{ name: 'Gradients 3' }] });
    assert.equal(r.title, 'Removed 1 swatch (Clean Now)');
    assert.equal(r.undone, true);
  });
});
