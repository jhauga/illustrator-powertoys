import { describe, test } from 'node:test';
import assert from 'node:assert/strict';

import { check, CORE, menu, modulesTable, promoteHeadings, readEntries, replaceRegion, rewriteLinks, section } from '../../tools/gen-docs.mjs';

const REPO = 'https://github.com/example/project';
const root = new URL('../..', import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1');

describe('links copied into docs/', () => {
  test('a page in docs/ by its path from there, anything else to the file on GitHub', () => {
    const md = 'See [the guide](docs/color-copy.md#use-it), [the log](CHANGELOG.md) and [a tool](tools/x.mjs).';
    assert.equal(rewriteLinks(md, '', 'docs', REPO),
      `See [the guide](color-copy.md#use-it), [the log](${REPO}/blob/main/CHANGELOG.md) and [a tool](${REPO}/blob/main/tools/x.mjs).`);
  });

  test('addresses, anchors and links in code are left alone', () => {
    const md = [
      '[site](https://example.com) [here](#a-heading) [root](/x.html)',
      'Type `[a](b.md)` to link.',
      '```',
      '[a](b.md)',
      '```',
    ].join('\n');
    assert.equal(rewriteLinks(md, '', 'docs', REPO), md);
  });

  test('the docs folder itself', () => {
    assert.equal(rewriteLinks('[home](docs/)', '', 'docs', REPO), '[home](.)');
  });
});

describe('regions and sections', () => {
  test('a region is replaced between its markers, an empty line on each side', () => {
    const text = 'a\n<!-- t:start -->\nold\n<!-- t:end -->\nb\n';
    assert.equal(replaceRegion(text, 't', 'new'), 'a\n<!-- t:start -->\n\nnew\n\n<!-- t:end -->\nb\n');
    assert.throws(() => replaceRegion('no markers', 't', 'x'), /no <!-- t:start -->/);
  });

  test("a section's body runs to the next level 2 heading", () => {
    const text = '# T\n\n## One\n\nfirst\n\n### Sub\n\nmore\n\n## Two\n\nsecond\n';
    assert.equal(section(text, 'One'), 'first\n\n### Sub\n\nmore');
    assert.equal(section(text, 'Two'), 'second');
    assert.throws(() => section(text, 'Three'), /no "## Three" section/);
  });

  test('headings move up one level, outside code', () => {
    assert.equal(promoteHeadings('### A\n#### B\n```\n### kept\n```\n## C'), '## A\n### B\n```\n### kept\n```\n## C');
  });
});

describe('the tables and the menu', () => {
  const entries = [CORE, { id: 'm', slug: 'my-module', name: 'My Module', summary: 'Does a | b.', starts: 'Off' }];

  test('the modules table links each page under the prefix and escapes pipes', () => {
    const table = modulesTable(entries, 'docs/').split('\n');
    assert.equal(table[0], '| Module | What it does | Starts | Docs |');
    assert.equal(table[3], '| My Module | Does a \\| b. | Off | [Guide](docs/my-module.md), ' +
      '[quickstart](docs/my-module_quickstart.md), [cheatsheet](docs/my-module_cheatsheet.md) |');
  });

  test("the menu lists each module with its quickstart and cheatsheet", () => {
    const yml = menu(entries);
    assert.match(yml, /- title: "My Module"\n {6}url: \/my-module\.html\n {6}children:\n {8}- \{ title: Quickstart, url: \/my-module_quickstart\.html \}/);
    assert.match(yml, /- \{ title: Home, url: \/ \}/);
    assert.match(yml, /external: true/);
  });

  test('the core comes first, then the modules by name, without the template or the probes', () => {
    const ids = readEntries(root).map((e) => e.id);
    assert.equal(ids[0], 'core');
    assert.ok(!ids.includes('template') && !ids.includes('spike-probes'));
    const names = readEntries(root).slice(1).map((e) => e.name);
    assert.deepEqual(names, [...names].sort((a, b) => a.localeCompare(b)));
  });
});

describe('the repository', () => {
  test('its docs are current', () => {
    assert.deepEqual(check(root), []);
  });
});
