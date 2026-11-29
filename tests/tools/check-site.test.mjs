import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { anchors, checkLocal, checkSite, htmlLinks, links, slug } from '../../tools/check-site.mjs';

const root = new URL('../..', import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1');

describe('headings and links', () => {
  test('a heading becomes the id GitHub gives it', () => {
    assert.equal(slug('Use it'), 'use-it');
    assert.equal(slug('Settings, menus and shortcuts'), 'settings-menus-and-shortcuts');
    assert.equal(slug('The `Copy Fill As` menu'), 'the-copy-fill-as-menu');
    assert.equal(slug("What's new?"), 'whats-new');
  });

  test('a repeated heading gets a number, and headings in code do not count', () => {
    assert.deepEqual([...anchors('# A\n## Notes\n```\n## Hidden\n```\n## Notes\n')], ['a', 'notes', 'notes-1']);
  });

  test('links and images outside code, with their lines', () => {
    const md = 'See [a](a.md) and ![b](b.png "B").\nType `[c](c.md)`.\n```\n[d](d.md)\n```\n[e](e.md#x)';
    assert.deepEqual(links(md), [
      { href: 'a.md', line: 1 },
      { href: 'b.png', line: 1 },
      { href: 'e.md#x', line: 6 },
    ]);
  });

  test("an HTML page's href and src values", () => {
    assert.deepEqual(htmlLinks('<a href="x.html?a=1&amp;b=2">x</a><img src="y.png" alt="">'), ['x.html?a=1&b=2', 'y.png']);
  });
});

describe('the published site', () => {
  const page = (body) => ({ status: 200, headers: new Map([['content-type', 'text/html']]), text: async () => body });
  const missing = { status: 404, headers: new Map(), text: async () => '' };

  test('every page it reaches inside the site must answer 200', async () => {
    const base = 'https://example.com/site/';
    const pages = new Map([
      [base, page('<a href="a.html">a</a><a href="b.html#part">b</a><a href="https://other.example/">out</a>')],
      [`${base}a.html`, page('<img src="assets/x.png">')],
      [`${base}assets/x.png`, { status: 200, headers: new Map([['content-type', 'image/png']]), text: async () => '' }],
    ]);
    const asked = [];
    const fetchFn = async (url) => {
      asked.push(url);
      return pages.get(url) || (/\/site\/[a-z-]+$/.test(url) ? page('') : missing);
    };
    const { problems } = await checkSite(base, root, { fetchFn });
    assert.deepEqual(problems, [`${base}b.html: 404`]);
    assert.ok(!asked.includes('https://other.example/'));
    assert.ok(asked.includes(`${base}color-copy`), 'each module by the address PowerToys Settings opens');
  });
});

describe('the repository', () => {
  test('every link in its docs points at something', () => {
    assert.deepEqual(checkLocal(root), []);
  });
});
