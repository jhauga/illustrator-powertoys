#!/usr/bin/env node
// Evaluates JavaScript in an open CEP window through its remote debugging
// port (ui/.debug), for checks no ExtendScript scenario can make: what the
// window shows, and round trips from the window's own bridge client.
// Needs PlayerDebugMode, which tools/dev-install sets.
//
//   node tools/integration/cdp.mjs --port 8701 --eval "document.title"
//   node tools/integration/cdp.mjs --port 8701 --file check.js
//   node tools/integration/cdp.mjs --port 8701 --screenshot build/settings.png
//
// The expression may return a promise. Prints the value as JSON; exit code 1
// when it throws, 2 when the window cannot be reached.

import { readFileSync, writeFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

async function call(port, method, params, timeoutMs) {
  const targets = await (await fetch(`http://127.0.0.1:${port}/json`)).json();
  const page = targets.find((t) => t.type === 'page' && t.webSocketDebuggerUrl);
  if (!page) throw new Error(`no page on port ${port}`);
  const socket = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((ok, fail) => {
    socket.addEventListener('open', ok, { once: true });
    socket.addEventListener('error', () => fail(new Error('could not connect to the window')), { once: true });
  });
  try {
    const reply = await new Promise((ok, fail) => {
      const timer = setTimeout(() => fail(new Error('the window did not answer')), timeoutMs);
      socket.addEventListener('message', (event) => {
        const message = JSON.parse(event.data);
        if (message.id !== 1) return;
        clearTimeout(timer);
        ok(message);
      });
      socket.send(JSON.stringify({ id: 1, method, params }));
    });
    if (reply.error) throw new Error(reply.error.message);
    return reply.result;
  } finally {
    socket.close();
  }
}

export async function evaluate(port, expression, { timeoutMs = 15000 } = {}) {
  const result = await call(port, 'Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true }, timeoutMs);
  if (result.exceptionDetails) {
    const d = result.exceptionDetails;
    throw new Error(d.exception?.description || d.text || 'exception');
  }
  return result.result.value;
}

export async function screenshot(port, file, { timeoutMs = 15000 } = {}) {
  const result = await call(port, 'Page.captureScreenshot', { format: 'png' }, timeoutMs);
  writeFileSync(file, Buffer.from(result.data, 'base64'));
  return file;
}

async function main(argv) {
  let port = 8701;
  let expression = null;
  let shot = null;
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '--port') port = Number(argv[++i]);
    else if (argv[i] === '--eval') expression = argv[++i];
    else if (argv[i] === '--file') expression = readFileSync(argv[++i], 'utf8');
    else if (argv[i] === '--screenshot') shot = argv[++i];
  }
  if (!expression && !shot) {
    console.error('cdp: give --eval <expression>, --file <path> or --screenshot <file>');
    return 2;
  }
  try {
    if (expression) console.log(JSON.stringify(await evaluate(port, expression), null, 2));
    if (shot) console.log(`Wrote ${await screenshot(port, shot)}`);
    return 0;
  } catch (error) {
    console.error(`cdp: ${error.message}`);
    return /connect|no page|fetch failed/.test(error.message) ? 2 : 1;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = await main(process.argv.slice(2));
}
